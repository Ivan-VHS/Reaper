# Mood Modifiers v1

**Status:** partial — reference parser, tree-walk runtime and bytecode VM implemented; native C17 vocabulary classifier implemented; native statement parsing and class declarations are not yet supported.  
**Contract:** `reaper.mood-profile.v1`

Mood modifiers attach a deterministic semantic profile to a function declaration. They are contextual identifiers, not globally reserved keywords: a descriptor remains usable as an ordinary identifier unless it appears immediately before `craft` or `scenario`.

## Syntax

```reaper
happy craft greeting() {
    yield "Hello"
}

ultra joyful craft launch_message() {
    yield "Ready"
}

melancholic craft rainy_day() {
    yield "Rain on the window"
}

superhappy craft is_ready() {
    yield true
}

supersad craft is_blocked() {
    yield false
}

super craft is_boolean(value) {
    yield value
}
```

A space-separated composition is also accepted: `super happy craft is_ready() { ... }` is the expanded form of `superhappy`; `super sad` is the expanded form of `supersad`.

## Two semantic layers

The five root forms are executable result contracts:

| Form | Required function result |
|---|---|
| `happy` | Any truthy value |
| `sad` | Any falsy value |
| `super` | A Boolean value (`true` or `false`) |
| `superhappy` / `super happy` | Exactly Boolean `true` |
| `supersad` / `super sad` | Exactly Boolean `false` |

A contract is checked after the function returns in both the tree-walk interpreter and bytecode VM. It does not rewrite or coerce the return value. A failed contract raises a runtime diagnostic at the call site and includes the function name and expected result.

The wider adjective vocabulary is descriptive metadata, not an implicit Boolean postcondition. For example, `melancholic craft message() { yield "rain" }` is valid and still returns text.

- **Intensity descriptors** annotate scale/energy. They do not change a function's step budget, privileges, scheduling, or return value.
- **Positive descriptors** set `valence = "positive"`.
- **Negative descriptors** set `valence = "negative"`.
- `superhappy` and `supersad` combine intensity with a strict positive/negative Boolean contract.

## Registered vocabulary

The exact spellings are case-sensitive. No stemming, inflection, fuzzy matching, or synonym guessing is performed.

### Intensity / SUPER

`super`, `ultra`, `hyper`, `mega`, `supreme`, `overdrive`, `hypersonic`, `colossal`, `mammoth`, `titan`, `titanic`, `monumental`, `gargantuan`, `cosmic`, `astral`, `celestial`, `transcendent`, `godlike`, `mythic`, `legendary`, `epic`, `heroic`, `unstoppable`, `invincible`, `relentless`, `ferocious`, `furious`, `blazing`, `scorching`, `volcanic`, `seismic`, `thunderous`, `booming`, `crushing`, `heavyweight`, `maximum`, `maxed`, `peak`, `apex`, `zenith`, `prime`, `sovereign`, `alpha`, `omega`, `supercharged`, `turbocharged`, `amplified`, `magnified`, `high-voltage`, `electric`, `untamed`.

### Negative valence / SAD

`sad`, `melancholic`, `melancholy`, `sorrowful`, `mournful`, `woeful`, `gloomy`, `somber`, `bleak`, `dismal`, `dreary`, `forlorn`, `desolate`, `lonely`, `lonesome`, `isolated`, `hollow`, `empty`, `numb`, `heartbroken`, `anguished`, `grief-stricken`, `tearful`, `weeping`, `wistful`, `nostalgic`, `regretful`, `remorseful`, `heavy-hearted`, `downcast`, `dejected`, `despondent`, `hopeless`, `melancholia`, `dirge-like`, `elegiac`, `lamenting`, `plaintive`, `bittersweet`, `fading`, `dim`, `shadowed`, `ashy`, `cold`, `frostbitten`, `rain-soaked`, `midnight`, `brooding`, `sullen`, `morose`, `tragic`.

### Positive valence / HAPPY

`happy`, `joyful`, `joyous`, `cheerful`, `merry`, `jovial`, `gleeful`, `elated`, `euphoric`, `ecstatic`, `blissful`, `radiant`, `sunny`, `sunlit`, `bright`, `luminous`, `beaming`, `bubbly`, `buoyant`, `upbeat`, `uplifting`, `exuberant`, `vibrant`, `lively`, `sprightly`, `playful`, `carefree`, `lighthearted`, `breezy`, `warm`, `golden`, `festive`, `celebratory`, `jubilant`, `triumphant`, `hopeful`, `optimistic`, `grateful`, `serene`, `content`, `tranquil`, `peppy`, `perky`, `zesty`, `sparkling`, `shimmering`, `feel-good`, `heartwarming`, `spirited`, `vivacious`, `sun-drenched`.

### Compound modifiers

- `superhappy` and `supersad` are exact compound forms.
- `superhappy` is equivalent to `super happy`.
- `supersad` is equivalent to `super sad`.

## Profile reflection

The reference runtime exposes `mood_of(function)`, returning the versioned profile map:

```reaper
ultra joyful craft launch_message() {
    yield "Ready"
}

emit mood_of(launch_message)["intensity"]  # "ultra"
emit mood_of(launch_message)["valence"]    # "positive"
```

The profile includes `schema`, `modifiers`, `intensity`, `valence`, `descriptors`, and `result_contract`. An ordinary unmodified function has an empty profile and no result contract.

## Composition and errors

- At most one intensity descriptor may appear on a declaration.
- Positive and negative descriptors cannot be mixed on the same declaration.
- A modifier cannot be repeated.
- At most eight modifiers may be attached to a function.
- Modifier lookup is exact and case-sensitive.
- Modifiers only bind to `craft` / `scenario` declarations in this implementation. They do not change an identifier's meaning in expression position.

Conflicting combinations are parse errors. Invalid function results are runtime errors, never silent coercions.

## Backend boundary

The native C17 frontend currently exposes the exact descriptor-family lookup and preserves the words as ordinary identifiers. Its statement grammar and runtime do not yet implement mood-modified function declarations. Class declarations are not part of the current Reaper reference grammar; class modifiers remain a future extension and are not claimed as implemented.
