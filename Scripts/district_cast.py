"""English performance notes for Residential and Industrial, indexed by GXT key."""
import re

VOICES = {
    "Bella": "hpp4J3VqNfWAUOO0d1Us",
    "Roger": "CwhRBWXzGAHq8TQ4Fs17",
    "Sarah": "EXAVITQu4vr4xnSDxMaL",
    "Laura": "FGY2WhTYpPnrIDTdsKH5",
    "Charlie": "IKne3meq5aSn9XLyUdCD",
    "George": "JBFqnCBsd6RMkjVDRZzb",
    "Callum": "N2lVS1w4EtoT3dr4eOWO",
    "River": "SAz9YHcvj6GT2YYXdXww",
    "Harry": "SOYHLrjzK2X1ezoPC6cr",
    "Liam": "TX3LPaxmHKxFdv7VOQHJ",
    "Alice": "Xb7hH8MSUJpSbSDYk0k2",
    "Matilda": "XrExE9yKIg1WjnnlVkGX",
    "Will": "bIHbv24MWmeRgasZH58o",
    "Jessica": "cgSgspJ2msm6clMCkdW9",
    "Eric": "cjVigY5qzO86Huf0OWal",
    "Chris": "iP95p4xoKVk53GoZ742B",
    "Brian": "nPczCjzI2devNBz1zQrb",
    "Daniel": "onwK4e9ZLuTAKqWW03F9",
    "Lily": "pFZP5JQG7iQjIQuC4Bku",
    "Adam": "pNInz6obpgDQGcFmaJgB",
    "Bill": "pqHfZKP75CvOlQylNhV4",
    "Jack Smith": "HqtBJeOfCFhCWFO8ocJ9",
    "Alexander": "bB0JfXBQGO8yFoTwdm8W",
    "Jacob": "HL5gV63zyFQqj0CXhajI",
    "Petr": "YmVg4ttFt2KSPXVlxpRw",
    "Advik": "DJfBpNdMZn27Yhy9NzQo",
    "Jerry": "QzTKubutNn9TjrB7Xb2Q",
    "Jeff": "vb8RH49e0si1kbXLLYLI",
    "Alden": "S9V0fuqWOqX0i8Kb8ctu",
    "Niko": "v9e5F9pKWRDItizJqtVi",
    "Villain": "3mITfRoOBESZH8BenTrM",
}

BOSSES = {
    "ste": {"ⅲ": "Billy Bob", "ⅳ": "Dr LaBrat", "ⅺ": "Red Valdez", "Ⅾ": "Guide"},
    "bil": {"Ⅽ": "Jerkov", "Ⅻ": "Sunbeam", "ⅺ": "Uno Carb", "Ⅾ": "Guide"},
}
LEADS = {
    "Guide": ("Roger", "wry"),
    "Billy Bob": ("Jack Smith", "gruff"),
    "Dr LaBrat": ("Alexander", "clinical"),
    "Red Valdez": ("Jacob", "coldly"),
    "Jerkov": ("Petr", "commanding"),
    "Sunbeam": ("Advik", "calmly"),
    "Uno Carb": ("Jerry", "menacing"),
}
# The same portrait can represent the speaker's faction or the mission's client.
# Character, voice, delivery, pitch ratio, lines.
ROLES = [
    ("Flambo Cortez", "Villain", "boastful", 1, [2063]),
    ("Police chief", "Brian", "delighted", 1.08, [2113]),
    ("Liquor man", "Will", "suspicious", .92, [2214]),
    ("The Hump", "Callum", "excited", 1.13, [2217]),
    ("Prison guard", "Harry", "shouting", .91, [2219]),
    ("Taxi passenger 1", "Eric", "impatient", 1, [2279]),
    ("Taxi passenger 2", "Sarah", "relieved", 1, [2281]),
    ("Taxi passenger 3", "Charlie", "impatient", .94, [2283]),
    ("Taxi passenger 4", "Jessica", "playful", 1, [2285]),
    ("Redneck foreman", "Chris", "shouting", .89, [2304]),
    ("Redneck passenger", "Liam", "upbeat", 1, [2306]),
    ("Z supervisor", "Daniel", "stern", 1, [2308]),
    ("Z crewman", "Adam", "confident", .9, [2310]),
    ("Dirk", "Jeff", "cocky", 1, [2394, 2395, 2396, 2399, 2400, 2411]),
    ("Grandpa", "Alden", "weary", 1, [2407]),
    ("SRS traitor", "Lily", "pleased", 1, [2489]),
    ("SRS driver", "George", "confused", 1.08, [2596]),
    ("SRS owner", "Matilda", "angry", 1, [2647]),
    ("Leo", "Callum", "grumpy", .88, [3165, 3166, 3168, 3169, 3181]),
    ("Satchmo", "Bill", "confident", .82, [3925, 3926, 3927, 3928, 3953]),
    ("Site manager", "George", "panicked", 1.16, [3182]),
    ("Krishna prisoner", "Eric", "relieved", 1.12, [3372, 3374, 3378, 3379]),
    ("Passenger A", "Jessica", "terrified", .93, [3408]),
    ("Passenger B", "Liam", "panicked", 1.1, [3409]),
    ("Passenger C", "Alice", "outraged", 1, [3411]),
    ("Passenger D", "Will", "terrified", 1.11, [3412]),
    ("Mercenary captain", "Daniel", "stern", .86, [3440, 3441, 3444, 3445, 3446]),
    ("Informant", "Charlie", "defiant", 1.12, [3462, 3463, 3999]),
    ("Jerkov's son", "Niko", "furious", 1, [3466, 3467, 3469, 3470]),
    ("Z dealer A", "Chris", "relaxed", 1.1, [3527]),
    ("Z dealer B", "Laura", "surprised", .94, [3529]),
    ("Z dealer C", "Harry", "casual", 1.13, [3531]),
    ("Z dealer D", "River", "playful", 1, [3533]),
    ("Mitsi dealer", "Sarah", "cheerful", 1.13, [3763]),
    ("Kovski street dealer", "Petr", "nervous", 1.18, [3764, 3767, 3768]),
    ("Tailed dealer", "Will", "whispers", 1, [3765]),
    ("Kovski lieutenant", "Niko", "defiant", .82, [3766]),
    ("Bulwark owner", "Harry", "angry", .84, [3886]),
    ("Agent Alpha", "Adam", "urgent", 1.09, [3983]),
    ("Agent Epsilon", "Sarah", "urgent", .89, [3984]),
    ("Agent Kappa", "George", "urgent", .89, [3985]),
    ("Uncle Vanka", "Bill", "hesitant", .93, [3994]),
    ("Bilovski", "Niko", "manic", 1.14, [4066, 4068, 4069, 4070]),
    ("Hot dog supplier", "Eric", "conspiratorial", .93, [4072]),
    ("Target Two", "Brian", "suspicious", .92, [4084, 4087]),
    ("Z technician", "Lily", "confident", 1, [4092]),
]
GUEST = {key: (name, voice, cue, pitch) for name, voice, cue, pitch, keys in ROLES for key in keys}
# Alternate members of each squad for individual combat barks.
for faction, keys, cast in [
    ("Zaibatsu", [*range(3174, 3180), *range(3281, 3285), *range(3364, 3367),
                  *range(3645, 3648), *range(3966, 3974)], ["Harry", "Charlie", "Eric", "Adam", "Chris", "Liam"]),
    ("Kovski", [3240, 3241, *range(3323, 3335), *range(3786, 3790), *range(3935, 3940), 3945, 3946],
     ["Petr", "Niko", "Callum", "Brian", "Daniel", "Bill"]),
    ("Army", range(4046, 4051), ["Adam", "Roger", "Charlie", "Bill", "Matilda"]),
    ("Krishna", [4061, 4062], ["Advik", "River"]),
]:
    for j, key in enumerate(keys):
        n = j % len(cast)
        GUEST[key] = (f"{faction} guard {n+1}", cast[n], "shouting" if n % 2 else "taunting",
                      [.9, 1.05, .97, 1.14, .94, .88][n])

SPECIAL = {
    3372: "pleading", 3374: "weary", 3379: "desperate", 3926: "worried", 3928: "alarmed",
    6146: "welcoming", 3230: "wry", 2399: "shouting", 2400: "impressed",
    2411: "mocking", 3462: "terrified", 3930: "whispers", 4084: "choking",
    4069: "frustrated", 4070: "apologetic", 3461: "furious", 2219: "panicked",
}
INTRO = {6146: "Guide", 6181: "Red Valdez", 6182: "Billy Bob", 6183: "Dr LaBrat",
         3489: "Sunbeam", 2397: "Dr LaBrat"}


def performance(city, key, text):
    portraits = BOSSES[city]
    role = INTRO.get(key, portraits.get(text[0]))
    line = (text[1:] if text[0] in portraits else text).replace("#", "").strip()
    if key in GUEST:
        _, voice, cue, _ = GUEST[key]
    else:
        voice, cue = LEADS[role]
        if re.search(r"\b(NOW|HURRY|FAST|QUICK)\b|hurry|seconds|running out|quick!", line):
            cue = "urgent"
        elif re.search("idiot|imbecile|how dare|you fool|moron|stupid|pathetic", line, re.I):
            cue = "angry"
        elif re.search("well done|excellent|fantastic|nice work|impressive|good work|congratulations", line, re.I):
            cue = "pleased"
        elif re.search("job is over|failed|arrested|disappointed|you lost|you killed|you destroyed", line, re.I):
            cue = "disappointed"
        elif re.search("stealth|quiet|sneak|don't let.*see|do not alert", line, re.I):
            cue = "quietly"
        elif line.endswith("?"):
            cue = "incredulous"
    return key, VOICES[voice], f"[{SPECIAL.get(key, cue)}] {line}"
