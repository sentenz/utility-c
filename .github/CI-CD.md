# Continuous integration and releases

## Reviewing a pull request

The [C workflow](workflows/c.yml) builds the debug, release and test presets on Ubuntu 24.04 for changes to source, tests and build inputs. Each job installs dependencies from `conan.lock` and passes the generated toolchain to CMake. The test job runs CTest with sanitizers and fails if no tests are discovered.

Open the workflow run and download `c-test-reports` for JUnit results and, after a successful test run, gcovr coverage. Reports are retained for 30 days. If a job fails before producing XML, inspect its step logs.

The [Trivy workflow](workflows/trivy.yml) retains SARIF reports. The repository variable `TRIVY_UPLOAD_SARIF` controls upload to GitHub code scanning. Set it to `false` to disable upload or `true` to enable it where code scanning is available. The default enables upload for public repositories.

## Repository settings

- **Pages** — Select GitHub Actions as the publishing source. [Doxygen](workflows/doxygen.yml) checks for `public/index.html` before uploading the site. Deployment runs only from `main`.
- **Dependency updates** — Set the Actions secret `RENOVATE_TOKEN` for [Renovate](workflows/renovate.yml). [Dependabot automation](workflows/dependabot-automerge.yml) targets verified single-commit patch updates. It requires repository auto-merge and permission for Actions to approve pull requests. Review required checks and branch rules before enabling it.
- **Releases** — Set `RELEASE_TOKEN` as an Actions secret for [semantic-release](workflows/semantic-release.yml). Use a fine-grained token scoped to this repository with read/write access to Contents, Issues and Pull requests. Its identity must be permitted to push release commits and tags. Tags pushed with the default workflow token do not trigger the downstream push workflow.

## Recovering release assets

A release tag such as `1.2.3` triggers the [SBOM workflow](workflows/trivy-sbom-sigstore.yml). It generates and scans CycloneDX and SPDX files, then signs and verifies both using GitHub OIDC. Public Sigstore signing exposes workflow identity metadata.

The tag can arrive before the GitHub release. If the release is still missing after about five minutes, the run retains the signed files as an artifact and emits a warning. A successful run can therefore leave the release without assets.

1. Confirm that the release is published and that its tag points to the intended commit.
2. Dispatch the workflow against the exact release tag, for example with `gh workflow run trivy-sbom-sigstore.yml --ref 1.2.3` from the repository. A branch dispatch skips the job. The upload replaces existing assets with matching names.
3. Check that the release contains `sbom.cdx.json`, `sbom.spdx.json` and a corresponding `.sigstore.json` bundle for each file.
