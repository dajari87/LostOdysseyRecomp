# Player privacy

The Windows player works offline. It has no application updater, telemetry, Discord presence or log uploader. Pipeline recipes are bundled locally.

If a matching shader pack is missing, you can accept a download at startup or decline and prepare shaders locally. You can also choose **Shader bundle → Download again** in Settings. By default, the player checks `index.json` **before showing the offer**. Declining skips the pack download. Accepting or requesting a redownload fetches the matching pack, if available. Both files come from the [freefrank/LostOdysseyRecomp shader-packs release](https://github.com/freefrank/LostOdysseyRecomp/releases/tag/shader-packs). GitHub and its download servers receive your IP address and normal HTTP request information. The player matches the pack locally and does not upload game files or saves.

Set `LO_SHADER_PACK_DOWNLOAD=0` to disable requests or `1` to automatically fetch missing packs. Developers can override the index address with `LO_SHADER_PACK_INDEX_URL`. Build with `-DLO_ENABLE_UPSTREAM_SHADER_PACKS=OFF` to remove download support entirely.

The installer reads local media and writes the selected content to a local destination. A custom path is recorded in game-path.txt.

Settings, user profiles, saves, mods, caches, logs and crash dumps can contain personal data, including local file paths. Review diagnostics before sharing. Debug captures are compressed locally using miniz.

The player does not require an account. Third-party mods, Steam, Windows, third-party overlays and GPU drivers have their own behavior.
