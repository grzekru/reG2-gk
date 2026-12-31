"""Build English dialogue from the original district scripts and e.gxt."""
import argparse
import concurrent.futures
import json
import os
from pathlib import Path
import struct
import subprocess
import threading
import urllib.error
import urllib.request
import wave
import zipfile

if __package__:
    from . import district_cast
else:
    import district_cast

CITIES = {"wil": "Downtown", "ste": "Residential", "bil": "Industrial"}

CAST = {
    "Bank terminal": "hpp4J3VqNfWAUOO0d1Us",  # Bella
    "Guide": "CwhRBWXzGAHq8TQ4Fs17",  # Roger
    "Cop": district_cast.VOICES["Jacob"],
    "Loony dealer": district_cast.VOICES["Villain"],
    "Lefty": "IKne3meq5aSn9XLyUdCD",  # Charlie
    "Dr ZitZaki": district_cast.VOICES["Alden"],
    "Elmo": "N2lVS1w4EtoT3dr4eOWO",  # Callum
    "Lance": district_cast.VOICES["Eric"],
    "J-Lab guard": "SOYHLrjzK2X1ezoPC6cr",  # Harry
    "Shady": district_cast.VOICES["Jerry"],
    "Dodo": district_cast.VOICES["Jeff"],
    "Elmo's brother": "bIHbv24MWmeRgasZH58o",  # Will
    "Gama Rei": district_cast.VOICES["George"],
    "Z-Men": district_cast.VOICES["Chris"],
    "Johnny Zoo": "nPczCjzI2devNBz1zQrb",  # Brian
    "Yute boss": district_cast.VOICES["Daniel"],
    "Trey Welsh": "pNInz6obpgDQGcFmaJgB",  # Adam
    "Refried Noodle": "pqHfZKP75CvOlQylNhV4",  # Bill
}
PORTRAITS = {"Ⅾ": "Guide", "Ⅼ": "Elmo", "ⅹ": "Johnny Zoo", "ⅺ": "Trey Welsh"}
# Portraits identify factions. Other characters sometimes use the boss's portrait.
GUESTS = {
    1144: "Cop", 1147: "Bank terminal", 1150: "Z-Men", 1197: "Refried Noodle",
    1240: "Z-Men", 1256: "Lefty", 1262: "Lefty", 1271: "Yute boss",
    1285: "Loony dealer", 1314: "Dodo", 1318: "Lance", 1320: "Lance",
    1386: "Gama Rei", 1463: "Elmo's brother", 1503: "J-Lab guard",
    1504: "J-Lab guard", 1647: "Dr ZitZaki", 1699: "Shady",
    7005: "Lance", 7006: "Elmo", 7010: "Z-Men",
}
SILENT = {1125, 1407, 1989}  # job status, debug placeholder, exit marker
DELIVERY = {
    "Guide": "wry", "Trey Welsh": "authoritative", "Johnny Zoo": "stern",
    "Elmo": "mischievous", "Cop": "gruff, smug", "Bank terminal": "monotone",
    "Refried Noodle": "ominous", "Loony dealer": "raspy, threatening", "Dodo": "low, deadpan",
    "Elmo's brother": "playful", "J-Lab guard": "angry", "Lance": "low, flirtatious",
    "Z-Men": "gruff, impatient", "Gama Rei": "urgent, low register",
    "Dr ZitZaki": "weary, calling out", "Shady": "gravelly, impatient",
    "Yute boss": "low and annoyed",
}
CUES = {
    "mocking": [1098, 1099, 1101, 1103, 1108, 1109, 1111, 1119, 7071, 7075, 7086],
    "coldly": [1094, 1096, 1097, 1114, 1116, 7080, 7081, 7083, 7090, 7091, 7097],
    "whispers": [1329, 1199, 1222],
    "sarcastic": [1143, 1163, 1164, 1167, 1223, 1260, 1309, 1513, 1609, 1635, 1684, 1691, 1719, 1744],
    "furious": [1146, 1248, 1253, 1259, 1286, 1326, 1375, 1405, 1612, 1637, 1655, 1674, 1728, 1758],
    "urgent": [1138, 1162, 1165, 1169, 1228, 1324, 1330, 1377, 1380, 1536, 1668, 1722, 1725, 1779, 1808, 1809, 1810],
    "delighted": [1003, 1009, 1439, 1440, 1441, 1447, 1448, 1449, 1508, 1759, 1761, 1805, 1806, 1807],
    "pleased": [1001, 1002, 1006, 1008, 1171, 1249, 1303, 1350, 1403, 1617, 1652, 1716],
    "disappointed": [1133, 1192, 1193, 1194, 1196, 1304, 1305, 1317, 1327, 1404, 1633, 1657, 1705, 7095],
    "defiant": [1256], "dry, skeptical": [1318], "nervous": [1262], "breathless, low voice": [7005],
    "welcoming": [1600], "serious": [1605, 1606, 1801], "relieved": [1802],
}


def dialogue(data, city="wil"):
    gxt = (data / "e.gxt").read_bytes()
    start = gxt.index(b"TDAT", 14)
    texts = {}
    for offset, raw in struct.iter_unpack("<I8s", gxt[14:start]):
        key = raw.rstrip(b"\0")
        if key.isdigit():
            pos = start + 8 + offset
            texts[int(key)] = gxt[pos:pos+2048].decode("utf-16le", "replace").split("\0")[0]

    keys = set()
    dynamic = set()
    main = next(p for p in data.iterdir() if p.name.lower() == city + ".scr")
    for path in [main, *sorted((data / city).glob("*.[sS][cC][rR]"))]:
        script = path.read_bytes()
        if path.parent == data:
            pointers = struct.unpack_from("<6000H", script)
            base = 12000
        else:
            pointers = struct.unpack_from("<1536H", script, 8)
            base = 3080 - pointers[0]
        for ptr in pointers:
            if ptr and 0 <= base + ptr <= len(script) - 10:
                _, opcode, _, _, key = struct.unpack_from("<5H", script, base + ptr)
                if opcode in (118, 279, 321):
                    keys.add(key)
                elif opcode in (263, 329):  # PHONE_TEMPLATE and DO_EASY_PHONE
                    dynamic.update(key + delta for delta in (-7, -6, -5, -4, -2, -1, 0, 1))
                elif opcode in (435, 436, 437):  # DEC_DEATH_BASE, five deaths and five arrests
                    first = struct.unpack_from("<H", script, base + ptr + 12)[0]
                    dynamic.update(range(first, first + 10))
    if len(keys) != {"wil": 348, "ste": 288, "bil": 471}[city]:
        raise ValueError(f"Unexpected {city} scripts ({len(keys)} briefs)")
    keys.update(k for k in dynamic if "DEAD BRIEF" not in texts[k])
    if city != "wil":
        # Exit markers and cash requirements are system messages.
        keys.difference_update({2910, 2911, 3752, 3753})
        first = [6146, 2001, 2272, 2551] if city == "ste" else [3230, 3400, 3160, 4060]
        for key in first + sorted(keys.difference(first)):
            yield district_cast.performance(city, key, texts[key])
        return
    if len(keys - SILENT) != 390 or len(set(CAST.values())) != len(CAST):
        raise ValueError("Check Downtown dialogue coverage and voice assignments before rendering")
    for key in sorted(keys - SILENT, key=lambda k: (not 1600 <= k <= 1624, k)):
        line = texts[key]
        actor = GUESTS.get(key, PORTRAITS.get(line[0]))
        if line[0] in PORTRAITS:
            line = line[1:]
        cue = next((tag for tag, ids in CUES.items() if key in ids), DELIVERY.get(actor, "urgent"))
        yield key, CAST[actor], f"[{cue}] {line.replace('#', '').strip()}"


def verify(path):
    with wave.open(str(path)) as clip:
        frames = clip.getnframes()
        if (clip.getnchannels(), clip.getsampwidth(), clip.getframerate()) != (1, 2, 24000):
            raise ValueError(f"Unexpected audio format in {path}")
        samples = clip.readframes(frames)
        if frames < 4800 or len(samples) != frames * 2 or not any(samples):
            raise ValueError(f"Empty or incomplete audio in {path}")


def mix(path, key):
    # These pickup lines are called out over traffic. Keep the energy of
    # the shout without making the speaker sound much younger.
    pitch = {"Z-Men": .82, "Gama Rei": .86, "Shady": .84, "Dr ZitZaki": .92,
             "Yute boss": .92}.get(GUESTS.get(key))
    if key in district_cast.GUEST:
        pitch = district_cast.GUEST[key][3]
    if not pitch or pitch == 1:
        return
    temp = path.with_suffix(".mix.wav")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(path), "-af",
                    f"rubberband=pitch={pitch},loudnorm=I=-17:TP=-2:LRA=9",
                    "-ar", "24000", "-ac", "1", str(temp)], check=True)
    verify(temp)
    temp.replace(path)


def render(out, token, item):
    key, voice, prompt = item
    target = out / f"{key}.wav"
    # Cache paid responses before conversion. Never repeat a request after an ambiguous failure.
    cache = out / f"{key}.mp3"
    lock = out / f"{key}.pending"
    if not cache.exists():
        lock.touch(exist_ok=False)
        request = urllib.request.Request(
            f"https://api.elevenlabs.io/v1/text-to-speech/{voice}",
            data=json.dumps(dict(model_id="eleven_v4", text=prompt, language_code="en")).encode(),
            headers={"xi-api-key": token, "Content-Type": "application/json"},
        )
        try:
            with urllib.request.urlopen(request, timeout=120) as response:
                audio = response.read()
                print(key, "credits", response.headers.get("character-cost"),
                      "concurrency", response.headers.get("maximum-concurrent-requests"), flush=True)
        except urllib.error.HTTPError as error:
            print(key, error.code, error.read()[:350], flush=True)
            raise
        cache.write_bytes(audio)
        lock.unlink()
    temp = target.with_suffix(".part.wav")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(cache), "-af",
                    "loudnorm=I=-17:TP=-2:LRA=9", "-ar", "24000", "-ac", "1",
                    "-c:a", "pcm_s16le", str(temp)], check=True)
    verify(temp)
    mix(temp, key)
    temp.replace(target)
    cache.unlink()
    print(key, "ready", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path)
    parser.add_argument("build", type=Path)
    parser.add_argument("--city", choices=CITIES, default="wil")
    parser.add_argument("--workers", type=int, choices=(1, 2, 3), default=2)
    parser.add_argument("--pack", action="store_true", help="Package a complete set for installation")
    parser.add_argument("--generate", action="store_true", help="Spend ElevenLabs credits on missing lines")
    args = parser.parse_args()
    out = args.build / "voices" / args.city / "en"
    missing = []
    lines = list(dialogue(args.data, args.city))
    for item in lines:
        target = out / f"{item[0]}.wav"
        if target.exists():
            verify(target)
        else:
            missing.append(item)
    print(f"{len(missing)} missing, {sum(len(row[2]) for row in missing)} prompt characters", flush=True)
    if args.generate and missing:
        token = os.environ["ELEVENLABS_API_KEY"]
        out.mkdir(parents=True, exist_ok=True)
        # ElevenLabs registers a shared voice on first use. Concurrent first
        # requests for the same actor conflict before synthesis starts.
        locks = {voice: threading.Lock() for _, voice, _ in missing}
        registered = set()

        def record(item):
            voice = item[1]
            with locks[voice]:
                if voice not in registered:
                    render(out, token, item)
                    registered.add(voice)
                    return
            render(out, token, item)

        with concurrent.futures.ThreadPoolExecutor(args.workers) as pool:
            jobs = {pool.submit(record, item) for item in missing[:args.workers]}
            queue = iter(missing[args.workers:])
            while jobs:
                done, jobs = concurrent.futures.wait(jobs, return_when=concurrent.futures.FIRST_COMPLETED)
                for job in done:
                    job.result()
                for _ in done:
                    item = next(queue, None)
                    if item:
                        jobs.add(pool.submit(record, item))
    elif missing:
        raise SystemExit(1)

    if args.pack:
        archive = args.build / f"{CITIES[args.city]}-English.zip"
        temp = archive.with_suffix(".tmp")
        with zipfile.ZipFile(temp, "w", zipfile.ZIP_DEFLATED) as pack:
            for key, _, _ in lines:
                path = out / f"{key}.wav"
                pack.write(path, path.relative_to(args.build))
        temp.replace(archive)
        print(f"Packed {len(lines)} lines in {archive}")


if __name__ == "__main__":
    main()
