# SignPath (not active until the Foundation approves)

This folder is the **intended** artifact configuration for [SignPath Foundation](https://signpath.org/) open-source signing. **Published GitHub releases are not SignPath-signed today.** Do not treat a download as signed until the GitHub Release assets show an Authenticode publisher of SignPath Foundation and `scripts\_sign.ps1` / the release workflow have actually signed that build.

After approval, create a SignPath project that uses:

| SignPath field | Value |
| --- | --- |
| Artifact configuration `app` | `artifact-configurations/app.xml` |
| Artifact configuration `installer` | `artifact-configurations/installer.xml` |
| GitHub variable `SIGNPATH_ORGANIZATION_ID` | organization id from the SignPath UI |
| GitHub variable `SIGNPATH_PROJECT_SLUG` | project slug (example: `dynamic-island-lux`) |
| GitHub variable `SIGNPATH_SIGNING_POLICY_SLUG` | policy slug from SignPath (often `release-signing`) |
| GitHub secret `SIGNPATH_API_TOKEN` | submitter API token |

The workflow [`.github/workflows/release.yml`](../.github/workflows/release.yml) signs only when `SIGNPATH_ORGANIZATION_ID` is set, on a **GitHub-hosted** `windows-latest` runner (SignPath OSS requirement). Order: sign `Dynamic Island Lux.exe`, package portable + Inno installer from that exe, then sign the installer.
