# Open questions

These items do not block the current foundation or independent implementation work.

| ID | Choice or evidence | Next useful action |
| --- | --- | --- |
| OWE-Q001 | Final transport callback shapes and non-interruptible programming handoff. | Exercise DS2431 and DS24B33 using fake traces before freezing the API. |
| OWE-Q002 | Which exact board, cable and switched assist meet OWE-D023? | Measure far-end voltage and timing on the ESP32-S3 candidate, including worst-case load and caller stalls. Keep pins out of the core. |
| OWE-Q003 | Full normative TEDS editions and template-definition rights. | Obtain authorized access; record clause mappings and permitted use without publishing restricted text. |
| OWE-Q004 | Independent TEDS integration and release policy. | The [TEDS repository](https://github.com/janhavelka/TEDS) exists. Keep both cores independent and adopt a reviewed exact version when the optional adapter and required codecs are implemented and qualified. |
| OWE-Q005 | Independent commercial readers and versioned sample images. | Acquire explicit fixtures for read and write interoperability, with redistribution permission for images. |
| OWE-Q006 | Read-only identification of revisions and alternative silicon. | Review documented identifiers; retain explicit configuration wherever identity remains ambiguous. |
| OWE-Q007 | Full authenticated-memory command documentation. | Review the full DS2432/DS28E54 material and its access terms before implementing security/provisioning. |
| OWE-Q008 | Class 1 analog/digital switching hardware. | Choose and characterize an electrical binding separately from the portable format codec. |
| OWE-Q009 | Additional-vendor guaranteed limits and command compatibility. | Obtain current full datasheets and specimens; never alias a clone from a marketing description. |
| OWE-Q010 | Verified builds for the [OWE-D024 matrix](prompts/VERIFICATION.md#backend-builds). | Record the exact board, SDK, dependency revisions and isolated consumer results for each combination. Leave untested combinations open. |
| OWE-Q011 | Full GX2431 V7.4 limits and supplied-silicon applicability. | Reconcile the full V7.3 comparison with the current complete manufacturer revision; resolve programming-power conditions and qualify GX2431D's own footprint. |
| OWE-Q012 | Normative maximum branches for every TEDS template and dialect. | Obtain the missing Annex A/TDL material and versioned normative text; keep the public-tutorial calculations separate from confirmed codec conformance. |

No blanket TEDS certification, universal reader compatibility, maximum cable length
or guaranteed transaction latency is established by this repository.
