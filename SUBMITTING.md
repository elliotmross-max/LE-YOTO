# Submitting LE-YOTO to the Schwung catalog

Not submitted yet. No release has been tagged.

## Before the first release

1. Install the public build on a Move and play it. It has only been checked off-device.
2. Choose a license and add a `LICENSE` file.
3. Confirm the author name in `le-yoto/module.json`.

## Release

```sh
git tag v0.6.0 && git push origin v0.6.0
```

The workflow builds the module, attaches `le-yoto-module.tar.gz` to the release and writes `release.json` on main.

## Catalog pull request

Add this object to `modules` in `module-catalog.json` of `charlesvestal/schwung`:

```json
{
  "id": "le-yoto",
  "name": "LE-YOTO",
  "description": "Eight-voice matrix synth with hold, polyrhythmic arp and valve-era returns",
  "author": "elliotmross-max",
  "component_type": "sound_generator",
  "subcategory": "polysynth",
  "github_repo": "elliotmross-max/LE-YOTO",
  "default_branch": "main",
  "asset_name": "le-yoto-module.tar.gz",
  "min_host_version": "0.11.5"
}
```

Schwung asks contributors to name any AI coding tools in the pull request. This project used OpenAI Codex and Claude.

## Two banks

The public build (`scripts/build.sh`) uses the original bank from `public_bank.py`. A local personal build (`build.sh`) uses a bank imported from a third-party plug-in. Never attach a personal build to a release: redistribution rights for that bank have not been established. Both builds use the module id `le-yoto`, so installing the public one over a personal one replaces its sounds.
