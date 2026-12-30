# kernelcaches

Source of truth for the kernelcache manifest downloaded by the 二狗 app
(`KernelCacheStore` in `demo/app/content_view.swift`).

- `manifest.json` is uploaded to the GitHub release tagged `kernelcaches`
  (asset name `manifest.json`).
- Each cache listed under `caches` is uploaded as an asset whose name equals
  its `file` field. GitHub rewrites `,` in asset names to `.`, so the asset
  file name uses dots; the app's local Documents name keeps the comma
  (`kernelcache.iPhone19,2-24A446`).
- Matching is exact on `hw.machine` and `kern.osversion` (`machine` +
  `build`). If a device/build has no entry, the app tells the user to find the
  exact `kernelcache.<machine>-<build>` file themselves and import it through
  `UIDocumentPickerViewController`.

Currently organized upstream caches:

| machine | build | OS | file |
| --- | --- | --- | --- |
| iPhone19,2 | 24A446 | iOS 27.0.1 | kernelcache.iPhone19.2-24A446 |
