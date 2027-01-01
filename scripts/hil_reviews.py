"""Join a proposed bench row to producer, integration and audit records. No I/O on the bus."""

import csv
import re

import check_promptset as reports
from hil_plan import admit
from hil_protocol import Stop, decode, uint


# Profile.h IDs -> producer report spellings. This is a cross-reference, not a
# list of supported commands. Unresolved declarations have no qualifying row.
PROFILE_NAMES = {
    1: "ds2431.a1", 2: "ds2431.a2plus", 4: "ds24b33",
    6: "ds24b33a.rev6", 8: "ds28e07.rev7", 9: "ds2433.1010", 10: "ds2430a.rev326",
    11: "ds28ec20.rev10", 12: "ds28ec20a.rev10", 13: "ds28e04-100.rev1211", 14: "ds28e05.rev3",
    16: "tmf0008.slvsiv3", 17: "tmf0020.slvsjq4", 18: "tmf0064.slvsjq6a",
    19: "ds2502.rev315", 20: "ds2505.071107", 21: "ds2506.062100", 22: "ds28e54.rev2",
    24: "gx2431d.v73", 25: "gxe00.v20", 28: "gx2505.v20",
}
BACKENDS = {1: (31, "esp-idf"), 2: (32, "arduino")}


def _packaged(folder):
    """First build of the exact example in each producer ledger, prior to comparison."""
    for producer, filename in ((31, "idf-31.csv"), (32, "arduino-32.csv")):
        with (folder / filename).open(encoding="utf-8", newline="") as stream:
            for item in csv.DictReader(stream):
                if producer == 31:
                    if item["mode"] != "example" or item["build"] != "1":
                        continue
                    token = "idf-esp32" + item["target"]
                    image = item["image_sha256"]
                    sdk, config = item["sdk"], item["sdkconfig_sha256"]
                else:
                    if (item["origin"] != "archive" or item["attempt"] != "1"
                            or item["mode"] not in ("basic", "multi")):
                        continue
                    token = item["mode"] + "-esp32" + item["setup"].split("-")[1]
                    image = item["image"]
                    sdk = "/".join(item[k] for k in ("platform", "arduino", "idf"))
                    config = item["sdkconfig"]
                yield (producer, item["setup"]), (item["revision"], token, image, sdk, config)


def _images(folder, records):
    legacy = {}
    for identity, data in _packaged(folder):
        admit(identity not in legacy, "duplicate packaged image")
        legacy[identity] = data
    # New rows are pinned alongside their audit, never supplied by a plan.
    path = folder / "hil-images.json"
    additional = decode(path.read_bytes()) if path.exists() else {}
    admit(isinstance(additional, dict), "image table")
    for stage in ("36", "37"):
        if stage not in records:
            continue
        review = records[stage]
        review["images"] = {}
        for key in review["accepted"]:
            _, speed, operation, optional = reports.route(key)
            identity = reports.scope_producer(key), reports.scope_id(key).split("/")[0]
            reviewed = None
            if identity in legacy and not optional and speed == "standard" and operation == "read":
                revision, token, image, sdk, config = legacy[identity]
                if revision == review["scope"][key]:
                    # esp32/Owner.h admits one read-only route. ArduinoOwner.h
                    # forwards the second line only for the multi shell.
                    lines = 2 if token.startswith("multi-") else 1
                    ports = [[n, identity[0] - 30, 0, 7] for n in range(lines)]
                    reviewed = dict(row=key, ports=ports,
                                    review_revision=review["revision"], row_revision=revision,
                                    source=revision, image_sha256=image, build=token, power=None,
                                    sdk=sdk, config_sha256=config)
            if key in additional:
                candidate = additional.pop(key)
                admit(isinstance(candidate, dict) and candidate.get("row") == key,
                      "wrong backend image row")
                if candidate["source"] != review["scope"][key]:
                    # D050 compares a clean candidate rebuild with the reviewed
                    # SourceRevision.h to the original packaged image.
                    admit(reviewed is not None and candidate["image_sha256"] != reviewed["image_sha256"]
                          and candidate == dict(reviewed, source=candidate["source"],
                                                image_sha256=candidate["image_sha256"],
                                                comparison=dict(source_header=reviewed["source"],
                                                                rebuilt_sha256=reviewed["image_sha256"])),
                          "missing or different D050 comparison")
                else:
                    admit(reviewed is None or reviewed == candidate, "different reviewed image")
                reviewed = candidate
            if reviewed:
                review["images"][key] = reviewed
    admit(not additional, "image without accepted backend row")


def load_reviews(root):
    """Read the indexed inputs using the prompt checker. The separate software
    gate checks full checkout history before attended use. Replay needs no Git.
    """
    docs = root / "docs"
    folder = docs / "reports"
    prompts = docs / "prompts"
    stages = reports.evidence_order(reports.decode_json(
        (prompts / "SEQUENCE.json").read_text(encoding="utf-8")))
    index = (folder / "index.md").read_text(encoding="utf-8")
    template = reports.report_instructions(index)
    indexed = {int(row[0]): row for row in reports.rows(index.split("\n## ", 1)[0], r"[0-9]+")}
    progress = list(reports.rows((prompts / "PROGRESS.md").read_text(encoding="utf-8"),
                                 r"\[[0-9]+\]\(.+\)"))
    records = {}
    selected = reports.EXTENSIONS | reports.BACKENDS | {36, 37, 54, 63}
    for stage, cell in zip(stages, progress, strict=True):
        n = stage["id"]
        if n in selected:
            status, data = reports.check_report(docs, stage, cell[2], indexed, None, template)
            if data is not None:
                records[str(n)] = dict(data, status=status, evidence_kind="report")
    _images(folder, records)
    return records


def _complete(records, n, synthetic):
    record = records[str(n)]
    admit(record["status"] == "COMPLETE" and record["reopened"] is None
          and record["evidence_kind"] == ("synthetic" if synthetic else "report"),
          "unavailable or substituted review")
    reports.check_revision(record["revision"], "review", None)
    return record


def _accepted(records, key, synthetic):
    producer = reports.scope_producer(key)
    owner = _complete(records, producer, synthetic)
    audit = _complete(records, reports.CLAIM_AUDIT[producer], synthetic)
    revision = owner["scope"][key]
    reports.check_revision(revision, key, None)
    admit(isinstance(audit["accepted"], list) and audit["accepted"].count(key) == 1
          and audit["scope"][key] == revision, "unaccepted or stale scope")
    if producer in reports.BACKENDS:
        admit(audit["inputs"][str(producer)] == owner["revision"], "stale backend review")
    return revision


def _integration(records, key, synthetic, backend):
    n = reports.scope_producer(key)
    integration = records[str(n)]
    sources = integration["uses"][key]
    choices = reports.PROFILE_PARTS if n == 64 else reports.BACKENDS
    selected = reports.check_row_producers(dict(id=n, requires_any=choices), key, sources)
    admit(n != 65 or selected == backend, "wrong backend integration")
    for source, revision in sources.items():
        producer = reports.scope_producer(source)
        if n == 64:
            reports.check_profile_row(source)
        if producer != 64:
            admit(integration["inputs"][str(producer)] == records[str(producer)]["revision"],
                  "stale integration")
        admit(_accepted(records, source, synthetic) == revision, "integration revision")


def _admit_route(plan, records, image, case, operation, synthetic):
    admit(type(synthetic) is bool and type(case) is int and case in (56, 57, 58)
          and operation in ("read", "program")
          and uint(plan["speed"], 1) and uint(plan["backend"]) and uint(plan["profile"])
          and re.fullmatch(r"[a-z0-9][a-z0-9._-]*", plan["setup"]), "invalid case or operation")
    profile = PROFILE_NAMES[plan["profile"]]
    stage, framework = BACKENDS[plan["backend"]]
    review_id = reports.CLAIM_AUDIT[stage]
    admit(plan["framework"] == framework or synthetic and plan["framework"] == "native",
          "wrong framework")
    speed = ("standard", "overdrive")[plan["speed"]]
    name = f"{plan['setup']}/{profile}/{speed}/{operation}"
    backend = f"{stage}:{name}"
    row = f"{case}:{name}"
    _, _, _, optional = reports.route(backend)
    if operation == "program":
        admit(not any(rom.lower().startswith("0b") for rom in plan["inventory"]),
              "mixed 0Bh programming")
        admit(plan["profile"] not in (9, 16, 17, 18), "missing maximum programming current")
        admit(plan["profile"] != 8 or plan["speed"], "missing maximum standard hold-off")
    scope = {backend: _accepted(records, backend, synthetic)}
    audit = records[str(review_id)]
    inputs = {str(review_id): audit["revision"]}
    pin = audit["images"][backend]
    admit(pin["row"] == backend and pin["ports"] == plan.get("ports")
          and pin["review_revision"] == audit["revision"] and pin["row_revision"] == scope[backend]
          and pin["source"] == plan["source"] and pin["build"] == plan["build"]
          and re.fullmatch("[0-9a-f]{40}", plan["source"]) and plan["source"] != "0" * 40
          and pin["image_sha256"] == image and re.fullmatch("[0-9a-f]{64}", image)
          and image != "0" * 64, "stale firmware or setup")
    assist = None
    if operation == "program":
        power = pin["power"]
        assist = power["assist"]
        admit(assist in ("switched", "continuous") and all(power[k] is True for k in
              ("independent_clock", "autonomous", "final_slot", "conditional")), "power verdict")
        admit(assist == "continuous" or (plan["profile"] in (1, 2, 10) and not plan["speed"]),
              "missing switched handoff bound")
    if case == 56:
        inputs["63"] = _complete(records, 63, synthetic)["revision"]
    if case == 58:
        inputs["54"] = _complete(records, 54, synthetic)["revision"]
        integrations = [f"64:{profile}/{operation}"] if optional else []
        if plan["speed"]:
            integrations.append(f"65:{name}")
        for key in integrations:
            scope[key] = _accepted(records, key, synthetic)
            _integration(records, key, synthetic, backend)
    # 57's matching local observation is joined by the campaign after replay.
    sources = set(scope)
    if case == 57:
        sources.add("56:" + name.rsplit("/", 1)[0] + "/read")
    reports.check_row_producers(dict(id=case), row, sources)
    return dict(row=row, uses=scope, inputs=inputs, alternative=review_id, assist=assist)


def admission(plan, records, image_sha256, case, operation, synthetic=False):
    """Check software evidence only. Authority, observation and measurements are independent."""
    try:
        return _admit_route(plan, records, image_sha256, case, operation, synthetic)
    except (KeyError, TypeError, IndexError, AttributeError, reports.CheckError) as error:
        raise Stop("missing or inconsistent review inputs", "rejected") from error


def extension_fixture(plan, profile=8):
    """Review-only synthetic case 58 selection. Deliberately lacks a dispatch plan."""
    return dict(evidence="synthetic", setup="synthetic-extension", profile=profile, speed=1,
                framework="native", backend=1, build=plan["build"], source=plan["source"],
                inventory=[])


def synthetic_reviews(plan, image_sha256, case, operation):
    """Produce labelled hypothetical review records, never an equipment grant."""
    records = {}

    def stage(n):
        return records.setdefault(str(n), dict(
            evidence_kind="synthetic", status="COMPLETE", revision=plan["source"],
            reopened=None, inputs={}, scope={}, uses={}, accepted=[], images={}))

    def accept(n, name, uses=None):
        key = f"{n}:{name}"
        producer = stage(n)
        review = stage(reports.CLAIM_AUDIT[n])
        review["scope"][key] = producer["scope"][key] = producer["revision"]
        review["accepted"].append(key)
        review["inputs"][str(n)] = producer["revision"]
        if uses:
            producer["uses"][key] = dict(uses)
            for source in uses:
                parent = reports.scope_producer(source)
                producer["inputs"][str(parent)] = stage(parent)["revision"]
        return {key: producer["revision"]}

    stage(63)
    profile = PROFILE_NAMES[plan["profile"]]
    part = profile.split(".")[0]
    backend = BACKENDS[plan["backend"]][0]
    speed = ("standard", "overdrive")[plan["speed"]]
    transition = {}
    if case == 58 and plan["speed"]:
        transition = accept(45, reports.TRANSITIONS.get(part, "45:dual-speed").split(":")[1])
    for action in (("read", "program") if operation == "program" else ("read",)):
        name = f"{plan['setup']}/{profile}/{speed}/{action}"
        sources = accept(backend, name)
        review = stage(reports.CLAIM_AUDIT[backend])
        power = None
        if action == "program":
            switched = plan["profile"] in (1, 2) and not plan["speed"]
            power = dict(assist="switched" if switched else "continuous", final_slot=True,
                         independent_clock=True, autonomous=True, conditional=True)
        review["images"][f"{backend}:{name}"] = dict(
            row=f"{backend}:{name}", ports=plan.get("ports"),
            review_revision=review["revision"], row_revision=stage(backend)["revision"],
            source=plan["source"], image_sha256=image_sha256, build=plan["build"], power=power)
        if case == 58 and part not in reports.BASELINE:
            owner = next(n for n, names in reports.PROFILE_PARTS.items() if part in names)
            row = f"{profile}/{action}"
            sources.update(accept(64, row, accept(owner, row)))
        if transition:
            accept(65, name, {**sources, **transition})
    return records
