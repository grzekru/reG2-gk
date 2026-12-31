# English voice packs

The repository includes [all 1,251 WAV files](../voices/) for offline playback. Linux and Windows SDL builds copy the directory beside the executable after linking. For an existing installation, copy the entire `voices/` directory beside `reg2`. You can also generate a separate ZIP per district and extract it there. The game selects the pack from the active single-player script, even when subtitles are in another language.

| District | Archive | Opening line | Spoken lines |
| --- | --- | --- | ---: |
| Downtown | Downtown-English.zip | voices/wil/en/1600.wav | 390 |
| Residential | Residential-English.zip | voices/ste/en/6146.wav | 338 |
| Industrial | Industrial-English.zip | voices/bil/en/3230.wav | 523 |

Use **Options → Sound → Dubbing** to adjust the volume. A setting of zero disables dialogue. The game plays local WAV files and never needs an ElevenLabs account or an internet connection.

## Checking a pack

From the repository root, pass the game's data folder and the directory containing the executable. The default check is offline and returns a nonzero exit code for missing or invalid clips.

```sh
python3 Scripts/downtown_voice.py /path/to/GTA2/data build_linux --city ste
python3 Scripts/downtown_voice.py /path/to/GTA2/data build_linux --city bil
```

Use `--city wil` for Downtown. To check the files in the repository directly, replace `build_linux` with `.`. Add `--pack` to build the ZIP from verified files. The script reads English text from `e.gxt` and collects message IDs from the main and mission scripts, including phone responses and death and arrest variants. It excludes exit instructions and diagnostic placeholders.

## Recording missing lines

Only `--generate` sends dialogue to ElevenLabs and spends credits. It requires the `ELEVENLABS_API_KEY` environment variable and FFmpeg with the rubberband filter. Check the missing count and character estimate before enabling generation. Cast and delivery notes for Residential and Industrial are in `Scripts/district_cast.py`. Supporting roles sometimes share a source actor and use different pitch and delivery settings.

When casting a supporting role, check the portrait shown by `GetBriefFaceIdx` in `Source/Hud.cpp`. Several speakers share each portrait. Use mature voices for the SRS and Krishna portraits and the default male face. For urgent lines, direct the delivery with the cue instead of raising the pitch.

A cached MP3 can be converted without a new request. A `.pending` file prevents duplicate billing after an interrupted request. Check the generation history for that line before removing the marker. If the clip was generated, save the original response as `<id>.mp3` in the same folder and run the conversion again.
