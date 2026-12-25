# MuseNote patch series

This branch is Verovio `version-6.2.0` (43f806031) plus the patches listed
below. They are carried for the MuseNote and MuseSync apps. Every other
file is unmodified upstream Verovio, under the same LGPL-3.0 licence.

## Patches

| # | Date | Commit | Files | Output change | Upstream status |
| --- | --- | --- | --- | --- | --- |
| 1 | 2026-09-25 | Fix two crashes in the PAE importer on malformed input (cherry-picked from 82a6aa3e5) | `src/iopae.cpp`, +13 / -5 | None for multi-line (`@clef:`) Plaine & Easie. A one-line (`%`) input with a key or time signature after the clef now reads them as the opening signatures instead of a change after an empty opening; ids of such input change, pitches do not | Offered as rism-digital/verovio#4450 and withdrawn; not upstream |
| 2 | 2026-09-25 | Keep an explicit xmlIdSeed on a thread that has not built an object yet (95ad8e834) | `include/vrv/object.h`, `src/object.cpp`, +10 / -2 | None for a load on a thread that already built a Verovio object. A seeded load on a fresh thread now keeps the seed (it got random ids) | Not offered upstream |
| 3 | 2026-09-25 | Return instead of assert when glyph not found (97d9daaf3, cherry-picked from upstream beeeb2150, in 6.3.0) | `src/doc.cpp`, +3 / -3 | Scores that crashed now render: a rest whose glyph the font lacks made `Doc::GetGlyphWidth` dereference a null glyph (SIGSEGV while laying out). No other output changes | Upstream (6.3.0) |
| 4 | 2026-09-25 | Decode GABC lyrics as UTF-8 (ba278bbe6) | `src/iogabc.cpp`, +1 / -1 | GABC lyrics with non-ASCII letters come out as written ("lé") instead of invalid UTF-8 (signed char) or "Ã©" (unsigned char) | Not offered upstream |
| 5 | 2026-09-25 | Skip the GABC header before reading the music (0baa9874a) | `src/iogabc.cpp`, +21 / -1 | A GABC file's header (`name: …;` lines and `%%`) is no longer read as lyric syllables; input without a header is unchanged | Not offered upstream |
| 6 | 2026-09-30 | Record the MIDI pitch each note is played at (eedc5ea3a) | `include/vrv/doc.h`, `include/vrv/midifunctor.h`, `include/vrv/toolkit.h`, `src/doc.cpp`, `src/midifunctor.cpp`, `src/toolkit.cpp`, +54 / -3 | None in the SVG, timemap, MIDI or MEI output. `GetMIDIValuesForElement` reports a note's pitch as the MIDI output plays it (staff transposition, octave lines, custom tuning), where it reported the notated pitch; new `Toolkit::GetMIDIPitches` (C++) | Not offered upstream |
| 7 | 2026-10-11 | Do not crash when the MIDI document cannot be built or holds a half octave line (c231613f0) | `src/midifunctor.cpp`, `src/toolkit.cpp`, +13 / -1 | Scores that crashed now load, play and export: an `<octave>` without a start or an end is left out of the MIDI as it is left out of the drawing, and a document its own MEI reader refuses is played as loaded, unexpanded, with a warning. None for a score that did not crash | Not offered upstream; `develop` of 2026-10-08 has both |
| 8 | 2026-10-12 | Do not leave an empty group behind in the MusicXML importer, nor pop the root group (1ec3b2c5c) | `src/iomusxml.cpp`, +9 / -2 | A MusicXML score with a `<part-group>` that has no part in it no longer carries an empty `<staffGrp>`: its MEI export loads again, and its MIDI and timemap are written from the expanded document (repeats played out) where tb.5 played it as loaded. A score with the end of a part-group that was never started now loads (it ended the process). No other id changes: the group is built, then removed. None for a score with neither | Not offered upstream; `develop` of 2026-10-08 has both |
| 9 | 2026-10-12 | Do not crash on a pedal without a start or an octave over a staff with no layer (db2307d47) | `src/midifunctor.cpp`, +5 / -1 | Scores that ended the process while their MIDI or timemap was written now play: a `<pedal>` whose `@startid` names nothing, and an `<octave>` over a staff with no layer in its measure, are left out of the MIDI. None for a score with neither | Not offered upstream; `develop` of 2026-10-08 has both |
| 10 | 2026-10-12 | Repair the MEI to Humdrum converter (Tool_mei2hum) (5e2fb6bb9) | `src/hum/humlib.cpp`, +88 / -15 | `Toolkit::ConvertMEIToHumdrum` only: the Humdrum it writes now holds the score (it was damaged for every score tried, and a chord ended the process). No SVG, timemap, MIDI, MEI or id changes: nothing else reaches the converter | Not offered upstream; `develop` of 2026-10-08 has all eleven faults |
| 11 | 2026-10-12 | Read a MusicXML octave line on its own part, and do not leave one waiting or open (1f1c88522); amended the same day by: Keep a MusicXML octave line on the staff it is written for, and end one that is never stopped on a note (1357f44c5), and by: Octave lines: no write past m_octDis for a staff the score does not have, and a stop is for its own staff's line first (8ed4a67e1) | `src/iomusxml.cpp`, +40 / -15, then +32 / -10, then +21 / -1 | A MusicXML `octave-shift` with no `<staff>` in a part that is not the first is on its own part (it was drawn over the first part, and its notes sounded an octave off); one with no note under it is not built (it took the next part's first note); one never stopped runs to the last note of its staff (it was not drawn, and its notes sounded an octave off). With the amendment: on a part of several staves a line starts on the first note of the staff its direction names (it took the next note read), and a line that waits for its first note is not taken away by another staff's stop. None for a score with none of these | Not offered upstream; `develop` of 2026-10-08 has all three |
| 12 | 2026-10-12 | Do not end the process on what the Humdrum reader or the MEI to Humdrum converter throws (15cd1c51a); amended the same day by: Do not read before the start of an empty syllable in the Humdrum reader (6d6edcbe5) | `src/iohumdrum.cpp`, `src/toolkit.cpp`, +19 / -1, then +7 / -5 | A Humdrum file the reader cannot parse is refused, and an MEI document the converter cannot read a number from gives no Humdrum, where either ended the process. None for a file that did not throw | Not offered upstream; `develop` of 2026-10-08 has both |
| 13 | 2026-10-12 | Humdrum export: a repeat's signs, the score's key and its changes, and five ways a conversion was lost (f762a7300); amended the same day by: Humdrum export: say a key of no sharps or flats, leave out a key that is no number, and two reads out of bounds (ba546c924) | `src/hum/humlib.cpp`, `include/hum/humlib.h`, +91 / -4, then +22 / -5 | `Toolkit::ConvertMEIToHumdrum` only: the Humdrum it writes has a repeat's start, one barline for a multi-measure rest, the key of a score that says it on its `<scoreDef>` or as `@keysig`, and a change of key or of meter after the start; a hairpin it cannot place, an octave out of all range and a rest with no meter no longer lose the conversion, read out of bounds or end the process. No SVG, timemap, MIDI, MEI or id changes | Not offered upstream; `develop` of 2026-10-08 has every one |
| 14 | 2026-10-12 | Do not put a section at index -1 when a repeat end follows a repeat end (d952f330d); amended the same day by: Read a repeat end with no repeat start as MusicXmlInput does: back to the last repeat start, or the beginning (31bb70748) | `src/expansionmap.cpp`, +19 / -6, then +24 / -15 | A score with no `<expansion>` of its own (ABC, Humdrum, MEI without one) in which a repeat end follows a repeat end with no repeat start between: it ended the process or lost a measure; every measure is now played, the second repeat from the last repeat start or the beginning, as `MusicXmlInput` has it (tb.8 alone: from where the first ended). None for a score whose repeats have their starts, nor for MusicXML, whose importer writes the expansion itself | Not offered upstream; `develop` of 2026-10-08 has it |
| 15 | 2026-10-13 | ABC: a double repeat however it is spelled, a repeat end with no start as ABC says, and no read before an empty field value (42b7c120f) | `src/ioabc.cpp`, `include/vrv/ioabc.h`, +63 / -5 | An ABC file with `::` or `:|:` (the sign was read as a repeat end alone, or not as a bar line at all), or with a repeat end that has no start after a repeat end or a double bar (it went back to the beginning, since tb.9; it goes back to that end or double bar, as ABC 2.1 says, and the start that is meant is written on its measure). The MEI of such a file changes, with the ids after a `::`. None for any other ABC file, and none for another format | Not offered upstream; `develop` of 2026-10-08 has all three |
| 16 | 2026-10-13 | Do not follow an order of play that costs more than any score's (in 26069d6fa and de66ee4e0) | `src/doc.cpp`, `src/iomusxml.cpp`, +29 / -1 | A score whose order of play would cost more than 1,000,000 by the count below (200 repeat ends in a row with no start) is played as written, once through, where its timemap and MIDI took minutes and a gigabyte; a MusicXML repeat is read as at most 100 times (a measure marked 2,000 times, which never came back, is played 100 times). None for a score within that cost: the dearest of the corpus comes to 30,000 | Not offered upstream; `develop` of 2026-10-08 has both |
| 17 | 2026-10-13 | A MusicXML clef for a staff the part does not have is passed over (in de66ee4e0) | `src/iomusxml.cpp`, +6 / -1 | A MusicXML part with a `<clef number>` for a staff it does not have, or does not have yet (its `<staves>` comes in a later measure), now loads; it ended the process. The clef is not built. None for a score without one | Not offered upstream; `develop` of 2026-10-08 has it |
| 18 | 2026-10-13 | Give a MusicXML note with no accidental written the sound its file says (b7b3512c9) | `src/iomusxml.cpp`, +25 / -1 | A MusicXML note with no `<accidental>` gets the sound its `<alter>` says, where the key and the accidentals the importer carries would play another key: its `<accid>` is given that `accid.ges` (a natural too, as `accid.ges="n"`), and a tie whose two notes are then of one pitch gets its end. Of the 2785 scores of the corpus 407 change in MIDI, pitch map and MEI (2968 `<accid>` lines and 507 `<tie>` lines; no line added or removed), 222 of them in drawing (244 of 3376 pages, each by its ties), and their Humdrum export; the timemap changes in none and no id of a document moves. None for a note that has an `<accidental>`, and none for MEI, ABC or Humdrum input | Not offered upstream. `develop` of 2026-10-08 reads `<alter>` too (PR #4383), but builds other objects and writes nothing for a natural |
| 19 | 2026-10-13 | Humdrum export: write the order a score is played in, as a label where each section and ending starts and one expansion list (09542e944); amended 2026-10-14 by: Humdrum export: an order of play past the limit at its least is not written (4c6f77118) | `src/hum/humlib.cpp`, +171 / -1, then +18 / -0 | `Toolkit::ConvertMEIToHumdrum` only. A score whose one `<section>` holds an `<expansion>` that names its `<section>` and `<ending>` children (every score that came as MusicXML: 2785 of the 2785 of the corpus) gains one line `*>[A,A1,A,A2,B]`, one line `*>A` for each of them that holds a note or a rest, and a line `!LO:TX:t=` right above the label of an ending whose bracket says something else than its number. Read back, it is played in that order, and its endings are endings. A measure the converter finds nothing in is no longer written; before, it took the barline of the measure before it. A carriage return in the words of a `<dir>` is a space. None for a score with no `<expansion>`, or with one the labels cannot say. The notes and the syllables of every export are as they were (2785 of 2785); three exports gain a barline that was lost. **Not to be shipped without patch 21.** No SVG, timemap, MIDI, MEI or id changes. With the amendment, an order past the limit of patch 27 at its least is not written | Not offered upstream; `develop` of 2026-10-08 writes neither |
| 20 | 2026-10-13 | Humdrum export: write the chord symbols, as text in a spine beside their staff (c92e8fa32) | `src/hum/humlib.cpp`, +115 / -67 | `Toolkit::ConvertMEIToHumdrum` only. A score with `<harm>` elements (2565 of the 2785) gains a `**cdata` spine after each staff that has one, a second line that says `*above` in it, and a line with nothing in the staves for each chord symbol that stands between two notes. Two symbols at one place are one token; the same text twice at one place is written once. A score with none is written as before. `HumGrid::setHarmonyCount` no longer writes one past the end of its counts for the hundred-and-first staff. **Declared limit: the chord symbols of a re-opened export do not follow a transposition.** No SVG, timemap, MIDI, MEI or id changes | Not offered upstream; `develop` of 2026-10-08 has the stub and the bound |
| 21 | 2026-10-13 | Humdrum reader: do not fold a whole-measure rest into the rest before it across a section label, nor one that stands under a chord symbol (c3a3eedb4) | `src/iohumdrum.cpp`, +30 / -2 | **Changes what a seeded load builds, for two kinds of Humdrum file.** A file in which the reader made one `<multiRest>` of a run of whole-measure rests that has (1) a non-null token of a `**cdata` spine on the line of a rest after the run's first, or (2) a section label (`*>A`) in its first spine between two of its rests, now keeps a measure of its own from each such rest on: it has more `<measure>` elements, every measure after that place has another ordinal, and the seeded ids of what is built after it move. Its chord symbols and its sections are no longer dropped. The patch makes no rest of several measures that was not made before. None for a file with neither: all 189 Humdrum files of the parity gate and all 2785 exports of tb.11 give the same MEI, byte for byte | Not offered upstream; `develop` of 2026-10-08 has both |
| 22 | 2026-10-13 | Humdrum export: a double barline, a dynamic at its beat and beside its hairpin, words where no note starts, the segno and coda signs, a mark given by the note it starts on, and a staff, a beat or a text the file says wrongly (22ebddf9e) | `src/hum/humlib.cpp`, +299 / -68 | `Toolkit::ConvertMEIToHumdrum` only. `right="dbl"` is written `=\|\|` (850 exports of the corpus hold one); a `<dynam>` is on the note of its beat where it was on the first note of its measure, and stays when a hairpin starts or ends on its note (17 exports of the corpus gain dynamics or hairpin signs that tb.11 lost, 38 dynamics and 19 signs; none loses one that tb.11 wrote); the words of a `<dir>` at a time no note starts (every "D.C. al Fine" and "To Coda") are written on the note before, where they were left out; `<repeatMark func="segno">` and `"coda"` are written `[segno]` and `[coda]`; a `<dir>` or a `<repeatMark>` with no `@tstamp` is written on the note, rest or chord its `@startid` names (MuseNote's own navigation marks). A `<dir>`, `<repeatMark>`, `<dynam>`, `<hairpin>` or `<staff>` for a staff the score does not have, and one whose beat is no number, is left out with a warning where it read past the end of a vector or lost the whole export; a measure that holds nothing but a change of clef keeps the barline before it. No SVG, timemap, MIDI, MEI or id changes | Not offered upstream; `develop` of 2026-10-08 has none of it |
| 23 | 2026-10-14 | What the engine says of a file is text, not the format of a message (57188f37b) | `include/vrv/vrv.h`, `src/toolkit.cpp`, `src/iohumdrum.cpp`, `src/iopae.cpp`, `src/convertfunctor.cpp`, +60 / -45 | None for any score. Forty-one log calls pass their text as the argument of `"%s"` where they passed it as the format: a percent sign in a score's words no longer ends the process when the score is exported to Humdrum, nor one in a Humdrum header line when the file is opened. The four log functions are marked as printf-like | Not offered upstream; `develop` not looked at for it |
| 24 | 2026-10-14 | ABC: no input ends the process, a tune's key is its own, and a text is not read past its end (31b351462) | `src/ioabc.cpp`, `include/vrv/ioabc.h`, `src/vrv.cpp`, +122 / -53 | An ABC file that ended the process, or never came back, now loads, or is refused where it holds no tune: a field, a decoration, a text or a tuplet that its line does not close, a `]` with no chord, lyrics under a line that ends in grace notes, a key of more than seven flats, a tempo that is no number, an `X` with no number or with no key after it, a key that is the file's last line or says nothing, a length too long for an int, a length of 0 divided by, and what an empty line left behind in the reader's lists. Two changes that are no crash: a tune with no sharps or flats in its key no longer takes over those of the tune read before it, in the same file or by the load before; and a text of any format that ends inside a character of several bytes ends before that character (bytes past the end of the text were read for it). None of the 194 ABC files of the parity set changes, and no output of the corpus | Not offered upstream |
| 25 | 2026-10-14 | ABC repeats: the implied start on a measure that begins with a bar line, an end or a double bar at the left of a measure, `[|`, a line that begins with `::`, and what stands against an ending sign (d322ed7c0) | `src/ioabc.cpp`, +42 / -14 | An ABC tune with a repeat end that has no start, where the measure to go back to begins with a bar line (lines that begin with `|`), or follows a double bar met at the left of a measure or a `[|`; a tune with a repeat end written after a bar line (`C | :| E`); a line of music that begins with `::` (it was read as an information field and lost); a note, a chord or a chord symbol written directly after `[1` (it was passed over with the sign). The MEI of such a tune changes: a `left="rptstart"` or `left="rptboth"` where there was `left="single"`, `"dbl"`, `"end"` or `"rptend"`, a `right="dbl"` for `[|`, the measures of a line that begins with `::`, the note after `[1`. None of the 194 ABC files of the parity set is written in one of these ways: none changes | Not offered upstream |
| 26 | 2026-10-14 | ABC: `Z` with no number is one measure of rest (3376852a7) | `src/ioabc.cpp`, +14 / -3 | `Z`, `Z0` and a `Z` with a number too long for an int are an `<mRest>` (they were a `<multiRest>` of 0, 0 and -1 measures: no time at all, or the notes after it not played after it). 14 of the 194 ABC files of the parity set change, 42 rests in them, each line `<multiRest xml:id="…" num="0" />` now `<mRest xml:id="…" />` with the same id and nothing else. `Z1`, `Z2` … are read as before | Not offered upstream |
| 27 | 2026-10-14 | The cost of an order of play is counted while the order is written (23ad9693e) | `src/doc.cpp`, `src/expansionmap.cpp`, `include/vrv/expansionmap.h`, `src/iomusxml.cpp`, +74 / -21 | None for an order that is followed: timemap, MIDI, pitch map, MEI and pages of all 2785 scores of the corpus are byte-identical. A score whose order is not followed (more than 1,000,000 by the count of patch 16) loads and plays as before, as written, in a fraction of a second where it took minutes or never came back; the `<expansion>` MusicXML's importer leaves in such a document now holds the beginning of the order only (2,253 references for twenty bars each marked ×100, where it held 20,810) | Not offered upstream |
| 28 | 2026-10-14 | MusicXML: files that ended the process: a `<chord/>` with no note before it, numbers that are none, and a part whose first measure does not begin with its `<attributes>` (2a99a405f) | `src/iomusxml.cpp`, +60 / -25 | A MusicXML file with a `<chord/>` on the first note of a layer, a rest whose `<display-octave>` is no number an int holds, a metronome mark whose `<per-minute>` is too large or too small for a double, a chord symbol whose `<degree-value>` is no number, a `<staves>` that is no number of staves, or a part whose first measure begins with a note now loads; each ended the process, the last for a second or later part and for a part of two staves, and read past the end of `m_octDis` in any part. One kind of file that loaded before changes: a score of one part of one staff whose first measure does not begin with its `<attributes>` has that part's id, name and instrument on its `<staffDef>` (it was a bare one, made at the end of the import), and an octave line in it is read (it was passed over). No score of the corpus is such: no output of the corpus changes | Not offered upstream |
| 29 | 2026-10-14 | The MIDI writer comes back from a meter whose unit is below one (35a5f9173) | `src/midi/MidiMessage.cpp`, +6 / -1 | A score whose meter has a unit below zero (a MusicXML `<beat-type>` of -1, or one too long for an int, which comes out below zero) loaded, was drawn and had a timemap, and its MIDI never came back: in the apps it opened and could not be played. It is written, with 0 for the power of two of that unit. None for a unit of 0 or more: the same power of two for each | Not offered upstream |
| 30 | 2026-10-20 | An MEI file's own order of play: no expansion within itself, nothing inside a measure, a copy of a copy (ca2190993) | `src/expansionmap.cpp`, `include/vrv/expansionmap.h`, +25 / -2 | An MEI file whose own `<expansion>` names itself, or two that name each other, or names a layer, staff or note (then a section, then it again), or a section and the section that holds it, now loads and plays; each ended the process (932 of 7,254 hand-made orders) or never came back (334). An expansion within itself, and an element that is no section, ending or measure nor an editorial element at their level (a reading, a choice and what it chooses between...), or that stands inside a measure, is passed over with a warning, as an element that is not there is. None for an order that names only sections, endings, editorial elements, measures and expansions, none inside a measure and no expansion within itself: no output of the corpus changes. Of the hand-made orders that came back on tb.13, 61 that name a staff, layer, note or a reading inside a layer, and 16 that name a section-level scoreDef, staffGrp, staffDef, sb or dir, play otherwise | Not offered upstream |
| 31 | 2026-10-20 | The cost of an order of play: one walk of the document, long ids weighed, nested expansions counted, nothing wraps (5abee1928) | `src/doc.cpp`, +71 / -13 | None for an order whose ids are under 64 bytes, that names no expansion, and whose references all carry their `#` or none does: the cost of every score of the corpus is the same (the dearest 29,977). An expansion the order names is counted as what it plays (sixteen expansions each naming the next twice played a section 65,536 times at a cost of 4, and the load did not come back, on tb.13 too): past the limit, the order is played as written. A section named with and without its `#` is one section, as `Expand` reads it. The count walks the document once (5,000 one-bar sections named once: 27.9 s, now 15.8 s for the whole load and exports); an id weighs 1 more for every 64 bytes, so an order of very long ids past the limit by it is played as written; a reference named more than 1,000,000 times is past the limit even if it names nothing; nothing wraps on 32 or 64 bits | Not offered upstream |
| 32 | 2026-10-20 | MEI: a staff the score has no staffDef for is refused (af3544ffe) | `src/iomei.cpp`, +13 / -1 | An MEI file with a shown `<staff>` whose `@n` the score's `<scoreDef>` has no `<staffDef>` for is refused with an error in the log, as one with a `<staffGrp>` without a `<staffDef>` is; it ended the process at load. None for a file that loaded | Not offered upstream |
| 33 | 2026-10-20 | Humdrum reader: a note outside ten octaves is not looked up in the tables of its accidentals and its linked ties (068def0c6) | `src/hum/humlib.cpp`, +30 / -13 | None for `**kern` notes and ornament notes in octaves 0 to 9. A note of octave 10 or more keeps its pitch and its accidental is played, not shown (`accid.ges`), as upstream already does for a note below the table; an ornament reaching outside the table gets no accidental; a linked tie on such a note is not linked (the two notes still tie). Each read or wrote outside a table of 70 or 400 entries; a file with such a linked tie, refused on tb.13, now loads | Not offered upstream |
| 34 | 2026-10-20 | Humdrum export: the terminal barline comes back from a grid whose last measure holds no slice (65919b6a2) | `src/hum/humlib.cpp`, +5 / -3 | None: `HumGrid::addLastMeasure` checks that its grid and its last measure hold something before it reads them (it called `back()` on an empty list). No converter reaches it through the functions the apps call on tb.13 | Not offered upstream |
| 35 | 2026-10-20 | Humdrum reader: an order of play is read up to what the engine follows (5e327725b) | `src/iohumdrum.cpp`, +9 / -2 | None for an order that is followed. A Humdrum file's own order of play is gathered as the engine's other writers gather one (`OrderOfPlay`) and stops past the limit: 100,000 labels never came back (stored in quadratic time, every later pass quadratic too) and load in 0.9 s; the order is played as written, as before, and its MEI holds the beginning of the list | Not offered upstream |
| 36 | 2026-10-20 | Humdrum reader: a **vvdata token of more than 64 words is one verse (632dd0376) | `src/iohumdrum.cpp`, +26 / -1 | None for a token of at most 64 words (a word is what stands between spaces), split as tb.10 splits it. A longer token is one `<verse>` holding its whole text: 3,000 words never came back (a pass over the document for every verse number) | Not offered upstream |
| 37 | 2026-10-20 | Humdrum reader: a line is read in time linear in its length (9033a960e) | `src/hum/humlib.cpp`, +4 / -1 | None: `HumdrumLine::getChar` reads the line in place, where it copied the whole line for every character (a line of 2 MB never came back) | Not offered upstream |
| 38 | 2026-10-20 | ABC: a tuplet with a number too long for an int, or of no notes, is none (25b554594) | `src/ioabc.cpp`, +28 / -9 | An ABC tuplet whose first number is 0, or whose first or second number does not fit an int, is no tuplet (with a warning), its notes read as written: `atoi` made `(99999999999` a tuplet of 1,215,752,191 notes, and the MIDI and the Humdrum export failed. None for a number that fits; none of the 194 ABC files of the parity set changes | Not offered upstream |
| 39 | 2026-10-20 | A staff's count of lines past what any staff has is five, from any format (6becedd2b) | `libmei/dist/atts_shared.h`, +8 / -1 | A staff of fewer than 0 or more than 32 lines, from any format, has five (a staff of two billion never came back); a count of 0 to 32 is kept, an unset one passes. Generated code: a regeneration of libmei or a base move carries it again. No output of the corpus or the parity set changes | Not offered upstream |
| 40 | 2026-10-20 | MusicXML: a part that begins with a note has the transposition its first attributes give (e0dd4d0a6) | `src/iomusxml.cpp`, +27 / -16 | A MusicXML part that begins with a note and has a `<transpose>` in its first `<attributes>` is transposed (it played as written). Nothing is built, no id moves. **Declared:** the `trans.diat` of a part with an `<octave-change>` is its `<diatonic>` and the octave (upstream took the `<chromatic>`'s semitones: a bass clarinet said a tenth for a ninth; MuseNote spells sounding notes from it), by that attribute alone: none of the corpus, whose seven parts with one transpose by whole octaves, where the two readings agree. A transposition given later in a part is still not read. No score of the corpus begins with a note | Not offered upstream |
| 41 | 2026-10-20 | MusicXML: an ending with a blank number, and one ending in two brackets, are played (495eb5f16) | `src/iomusxml.cpp`, +29 / -7 | **Changes the order of play of 19 scores of the corpus, by design.** An ending with a blank number (MusicXML 4.0: there is an ending, the writer could not tell which) is the pass after the last, and one ending written as two brackets is played whole; both were never played (15 scores, 99 notes). Only the `<expansion plist>` of their MEI changes, and their timemap and MIDI; no object is built that was not, no id moves, no pitch changes, the page is the same. Three of the 19 lost no note: a second bracket of a first ending is heard on the first pass too (2), a "1st time only" bracket on pass 1 as well (1) | Not offered upstream; `develop` of 2026-10-20 has the same code |
| 42 | 2026-10-20 | MusicXML: an ending whose pass a repeat has already left is the next pass (01d1beae7) | `src/iomusxml.cpp`, +3 / -3 | **Changes the order of play of 7 more scores, by design**: an ending numbered like one before it after that one's repeat (a file that contradicts itself; in three of the six the bracket's text says the right number) is the next pass, where it was never played (46 notes). Only the order of play, timemap and MIDI | Not offered upstream |
| 43 | 2026-10-20 | MusicXML: a D.S. looks for its segno, and a To Coda for its coda (2abe20548) | `include/vrv/iomusxml.h`, `src/iomusxml.cpp`, +12 / -9 | **Changes the order of play of 2 more scores, by design**: a `<sound dalsegno>` naming a coda's label is passed over with the warning it always had, where it jumped forward to the coda (194 notes never played); a segno and a coda in one measure both count. Only the order of play, timemap and MIDI | Not offered upstream; `develop` of 2026-10-20 has the same code |
| 44 | 2026-10-20 | The engine's fractions are exact while a result fits an int, and the nearest one toward zero that fits when it does not (010630a20) | `include/vrv/fraction.h`, `src/fraction.cpp`, `src/durationinterface.cpp`, +78 / -42 | **Changes the timemap of one score of the corpus, by design**: Wave, whose 488 entries are in time order (four were out of it; its MEI, MIDI and the notes it starts do not change). Each term of `vrv::Fraction` is taken in 64 bits and reduced before it is stored; a result that does not fit an int is the fraction nearest to it toward zero that does. A tuplet or a time whose terms passed an int no longer wraps (a bar's first tuplet of 32768 notes put a time before one it follows; 1000 bars of partial tuplets of 251 gave times below zero). An MEI note with dots below 0 lasts as one with none, and dots that add less than an int's fraction holds add nothing; an element of `@num="0"` in a tuplet (no valid MEI) lasts as its tuplet says, where the 0 took the tuplet's ratio away too. A time past what the terms hold is the largest they hold (2,147,483,647 quarter notes in the timemap). The mensural durations still multiply `@num` in an int | Not offered upstream |
| 45 | 2026-10-20 | Humdrum export: a score of staves with no measure has one to be written into, and neume notation is refused (3681b2a75) | `src/hum/humlib.cpp`, +15 | `Toolkit::ConvertMEIToHumdrum` and `getHumdrum` only. A chant read from GABC (all three of the parity set's) and a mensural MEI with its clef in the layer ended the process; the mensural score is written with its notes, and a score of neume notation is refused with an error in the log (its export held a clef and no note, when it came back at all). None for any other score that converted | Not offered upstream |
| 46 | 2026-10-20 | MEI: a staffDef of the score with no @lines is a staff of five lines (426a49816) | `src/iomei.cpp`, +8 | An MEI `<staffDef>` of the score's `<scoreDef>` with no `@lines` (MEI allows it) kept the unset value: its staff was drawn with no line, and layout and drawing overflowed in six files. It has five, and the MEI the engine writes says `lines="5"` on it. None for a file whose staffDefs say their count | Not offered upstream |
| 47 | 2026-10-20 | The timemap passes over a hidden staff, as the alignment does: a hidden ossia staff has no staffDef (a83138c05) | `src/midifunctor.cpp`, +4 | An MEI file with a hidden ossia staff (an `<oStaff>` with no layer the engine reads, or any ossia under `ossiaHidden`) loaded and drew, and its timemap, MIDI and pitch map ended the process. None for a file whose timemap came back | Not offered upstream |
| 48 | 2026-10-25 | A score definition's insert flag starts false (1aadb2e1b) | `src/scoredef.cpp`, +1 | `ScoreDef::Reset` left `m_insertScoreDef` unset, and `ScoreDefSetCurrentFunctor` read it for a first measure no score definition with a clef, key, meter or mensuration came before (a GABC chant, a mensural score; UBSan: a load of a value that is no bool). None where the flag was set before it was read | Not offered upstream |
| 49 | 2026-10-25 | MusicXML: a tuplet's numbers are read as the int they are (22792787b) | `src/iomusxml.cpp`, +2 / -2 | A MusicXML tuplet whose `<actual-notes>`, `<normal-notes>` or `<tuplet-number>` passed 32,767 wrapped in a `short int` and was timed as one the file does not write (3 in the time of 40000 as 3 in the time of 1). None for numbers up to 32,767: none of the corpus is larger | Not offered upstream |
| 50 | 2026-11-11 | MusicXML: write the sign of a note whose page would not show its sound (ca114f5) | `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, +379 | A MusicXML note with no `<accidental>` whose page would read another sound than it plays gets the sign of that sound, on the `<accid>` the importer built: 1,336 signs in 160 of the 2,765 MusicXML scores of the corpus, whose MEI export and drawing change (640 outputs: each one's page, MEI and two locator exports). The MEI is byte for byte what MuseNote's Dart pass wrote (V3_2_0_09). No id of a document moves, and no MIDI, pitch map or timemap changes. None for a score with no such note, and none for MEI, ABC or Humdrum input | Not offered upstream |
| 51 | 2026-11-12 | MusicXML: a tuplet holds only the notes its bracket covers (00483f1); amended the same day by: MusicXML: patches 51 and 52 as the corpus gate found them (a2aed60) | `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, +84 / -1, then (with patch 52) +28 / -16 | A beam and a tuplet that start on one note nest by where each really ends in the note's own voice; a tuplet's stop closes what was opened inside it and goes on past it (a beam then ends with the tuplet, with a warning), after the note's own beam end, and the chord the note begins stays open. 7 scores of the corpus change: each tuplet holds only its bracket's notes, and the notes after it play their own time. The objects are built in the same order: no id moves | Not offered upstream |
| 52 | 2026-11-12 | MusicXML: a gap, a hidden rest and an unbracketed tuplet note play their time (6650892); amended the same day by a2aed60 (above) | `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, +199, then (with patch 51) +28 / -16 | A `<forward>` or hidden rest whose length is no sum of written values where it stands, and a note, chord or rest timed by a `<time-modification>` that no `<tuplet>` shows, is set in a tuplet that shows neither bracket nor number, holding written values that add up exactly; a gap that is a sum of written values is written as those values, counted in whole ticks. A walk after the import does it: the import's spaces keep their ids, the surplus ones go, the new tuplets and spaces take ids after every other. 9 scores: 50 spaces rewritten, 39 spaces gone, 31 unseen tuplets | Not offered upstream |
| 53 | 2026-11-12 | MusicXML: a rest or note is written as its ticks play it (cb58fcb) | `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, +91 / -1 | A rest that fills its bar but is typed as another length is the bar's rest (`<mRest>`, the same object and id), as the importer's own comment says; a note, chord or rest whose ticks make a written value (a power of two, up to two dots) and whose type says another is written that value; a grace rest is left out, with a warning. Not for a note in a tuplet, with a time-modification or of a tremolo. 16 scores: 33 rests become bar rests, 9 values are written as they play, 3 grace rests go | Not offered upstream |
| 54 | 2026-11-12 | Tuplets: nested ratios multiply, every MusicXML tuplet level is read, ABC tuplets hold the notes ABC gives them (11e1428) | `src/layerelement.cpp`, `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, `src/ioabc.cpp`, `include/vrv/ioabc.h`, +348 / -129 | A tuplet inside a tuplet plays the product of the ratios (MEI's rule; the innermost alone was read): an MEI file, or a MusicXML file that numbers each level, with nested tuplets plays otherwise, and no score of the corpus has one. A nested MusicXML tuplet holds its own level's ratio (3 and 3 where the inner one said 9); two tuplets that start or stop on one note are both read. An ABC tuplet holds the notes ABC gives it: 13 of the 194 ABC files of the parity set change (180 tuplets built where 130 were, and the notes that went with the lost ones are back; their generated ids move). Every MusicXML, MEI, Humdrum and PAE output of the corpus is byte-identical | Not offered upstream |
| 55 | 2026-11-12 | What a reader asks of the engine: no staff labels, the channels of staves; a text keeps its own spaces through MEI (d6caaaf); amended the same day by: The channels given to staves reach the document the MIDI is written from (bc4c9fe, tb.19) | `include/vrv/options.h`, `src/options.cpp`, `src/view_page.cpp`, `src/doc.cpp`, `src/iomei.cpp`, +43 / -4 | Two options, both off by default: `staffLabelsHidden` (labels are not drawn and leave no room) and `midiStaffChannels` (a listed staff plays on the channel given). With both off no page, MEI, timemap or pitch map of the corpus changes. The MEI reader keeps a space at the start or end of an element's text unless the run holds a line break: 92 MIDI files of the corpus change, in the spaces of 3,673 lyric texts and one track name (the MIDI is written from the document read back from its own MEI) | Not offered upstream |
| 56 | 2026-11-13 | MusicXML: an ending is played in the passes its number names, also where plain bars stand between the endings of a repeat; after a jump back the last ending of the repeat is the one played (6bca52a) | `src/iomusxml.cpp`, +58 / -5 | **Changes the order of play of 272 scores of the corpus, by design.** `MusicXmlInput::CreateExpansion` played the bars of a repeat again whole, an ending among them too: with plain bars between a first ending and the bar that holds its repeat sign, the ending numbered 1 was played on pass 2 as well (and after a D.C. or D.S. although it is not the last). Their MIDI, timemap, pitch map and the `<expansion>` of their MEI change; no page and nothing else of any MEI does. One score (Song For Guy) no longer plays a first ending's bar at all, which only its jump-back pass reached | Not offered upstream |
| 57 | 2026-11-13 | One rule for the order of play, for every format: the general rule (MEI, ABC, Humdrum and any score with no order of its own) reads endings and jumps as the MusicXML reader's does (aefcf4e) | `src/expansionmap.cpp`, `include/vrv/expansionmap.h`, `src/iomusxml.cpp`, `include/vrv/iomusxml.h` | **Changes the order of play of scores that are not MusicXML and have endings, jumps, or measures inside sections, by design.** `ExpansionMap::GenerateExpansionFor` knew repeat signs only, and only measures standing directly in the one section: an ending was played in every pass, no jump was taken, and a score with its measures in endings or sub-sections played no repeat. No output of the corpus changes (21,743 outputs, 0 differ): MusicXML goes through the same code as before, and no bundled score of another format has an ending or a jump | Not offered upstream |
| 58 | 2026-11-14 | ABC: the reader rebuilt on the standard, in two halves: the text read into tunes, each tune written into the score (882ff86) | `src/ioabc.cpp`, `include/vrv/ioabc.h`, `src/expansionmap.cpp`, `include/vrv/expansionmap.h` | **Changes how ABC is read, by design** (MuseNote root cause RC6). Replaces patches 7, 13, 22, 31, 41 and 49's work in the reader. No output of the corpus moves but the ABC inputs' MEI (194 of 21,743). MuseNote's ABC export of 2,765 songs read back: 2,359 play the same in every aspect (56 before); 1,037 hand-written tunes against abc2midi: 984 the same (603). A stored ABC score's notes keep their locator where the old reader read them rightly: 99.6% (hand-written tunes), 93% (MuseNote's exports) | Not offered upstream |
| 59 | 2026-11-14 | ABC: a file is told by its tunes, and its file header sets the defaults of every tune (8db7dda) | `src/toolkit.cpp`, `src/ioabc.cpp` | **Reads ABC files the engine refused or misread.** `IdentifyInputFrom` looked at an ABC file's first character only; a file that began with an empty line, a comment or a file header (ABC 2.1, 2.2) was taken for MEI, PAE or GABC. Of 1,055 hand-written files and tunes read by detection alone, 345 were read before, 1,055 now. No output of the corpus changes (21,743 outputs, 0 differ) | Not offered upstream |
| 60 | 2026-11-14 | Expansion: every tie, slur and line of the score as played is judged by the order of play (b1b4318) | `src/expansionmap.cpp`, `include/vrv/expansionmap.h`, `src/doc.cpp`, +221 | **Changes what 192 scores of the corpus play, by design** (MuseNote root cause RC18, finding W53). A copy of a spanning element got its end when it was made, or as a count of played bars: the second time through or after a jump a tie ended on another pass's note, or on one already played (a note held for the wrong length, its end note attacked again, or a note held past the end). 227 MIDI outputs of 21,743 change (192 songs and 35 corrected files of the same songs); no page, MEI, timemap, pitch map or id | Not offered upstream |
| 61 | 2026-11-14 | Order of play: a repeat sign on the page is played (58ac878) | `src/expansionmap.cpp`, `src/iomusxml.cpp`, +30 | **Changes the order of play of 26 scores of the corpus, by design** (MuseNote root causes RC19, RC20; findings W54, W51). A repeat sign at the end of the last ending of its group was never taken (the passes were those its endings name only), and at a barline that holds an ending's stop the MusicXML reader dropped the repeat's count. Their MEI `<expansion>`, MIDI, timemap and pitch map change (186 outputs of 21,743, with the ended originals and corrected copies of the same songs); no page and no note id | Not offered upstream |
| 62 | 2026-11-14 | MusicXML: a tie joins a note to the next note of its voice (62fff07) | `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, +125 / -32 | **Changes what 31 corpus files play, by design** (MuseNote root cause RC21, finding W55): 41 ties in 27 songs joined a note to a later note of its pitch, one to 79 notes on (the notes between not heard as written); a one-note tie silenced its note. Their MEI, page and MIDI change. The MEI of 287 more scores loses 3,022 ties that had a start and no end (empty groups on the page, never heard); nothing drawn or heard changes there. 1,303 outputs of 21,743 in all; no note id | Not offered upstream |
| 63 | 2026-11-14 | Order of play: an ending is played in every pass its label names and its signs reach (7795a50, 3788b5f, f582922) | `src/expansionmap.cpp`, `include/vrv/expansionmap.h`, +61 / -15 | **Changes the order of play of 7 scores of the corpus, by design** (MuseNote root causes RC26, RC27, RC29; finding W56). An ending's label was read as a list only where commas stood between its numbers ("1.2." the first pass alone, "1-5" passes 1 and -5); every pass a label named was played, as if a sign sent the play back for each; and a sign further on brought round an ending that has its own, passing its second time over. Their MEI `<expansion>`, MIDI, timemap and pitch map change (41 outputs of 21,743 with the locator copies); no page and no note id | Not offered upstream |
| 64 | 2026-11-14 | Order of play: a jump is what its sound says, taken the times it names, as many as its barline holds (5533c67); amended the same day by: MusicXML: ask a sign's sound only where it has one (0e46341), tb.29 | `src/expansionmap.cpp`, `include/vrv/expansionmap.h`, `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, +165 / -59 | **Changes 13 scores of the corpus, by design** (MuseNote root causes RC34, RC35, RC36, RC38, RC39): a jump drawn as a sign alone is that jump in the score (Arriverderci Roma, Ein bißchen Frieden and its v2, Het Dorp, Mexican Hat Dance, Oblivion: their MEI, SVG and ids, no timing); the marks of the bars a multi-bar rest spans are read (Superstition jumps; 10,000 Reasons, I'm So Lonesome I Could Cry, Music to Watch Girls By and Sweet Hour of Prayer play their tempo; Afro Blue and My Tribute show their words). A jump's named times, two jumps at a barline and a repeat taken after the jump in endings change no corpus score: the corrected song files of MuseNote plan V3_2_0_44 use them | Not offered |
| 65 | 2026-11-14 | The score keeps what its file says of its order of play (9dcdca2) | `src/expansionmap.cpp`, `include/vrv/expansionmap.h`, `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, +175 / -31 | **Changes the MEI of 36 corpus scores, by design** (MuseNote root cause RC41): a mark keeps the label of its coda or segno (`@label`) and a jump its named times (`@type` token `times-2.3`), a repeat end its count and after-jump (`repeat-N`, `after-jump`), and a jump given by a sound alone gets a mark that draws nothing (6 scores; their ids move, the annotation locator re-anchors every mark: 0 failures). No order, timing or pitch changes; the page only by the labels' tooltips. The rule for a score with no order of its own reads them, so an MEI file plays as its MusicXML | Not offered |
| 66 | 2026-11-14 | A jump written as its words, or a target as its sign, is played (a371841) | `src/iomusxml.cpp`, `include/vrv/iomusxml.h`, `src/expansionmap.cpp`, +148 / -8 | **Changes the order of play of 49 live songs and 7 superseded versions, by design** (MuseNote root cause RC42): the MusicXML reader reads a jump written as the words of MuseScore's vocabulary and a target written as its sign, where no `<sound>` gives its kind; a kind the score's sounds give is played by them, its words and signs print (an untyped `<dir>`, above the staff where unplaced); a coda sign in a To Coda's measure is that To Coda's; the order of play takes a jump naming its kind's default label to the first target of its kind. The MEI and page of 85 more change (words typed, signs print); ids move where a sign becomes print (annotation locator: 0 failures) | Not offered |
| 67 | 2026-11-15 | Order of play: a repeat played after the jump plays as the first time, and its Fine or To Coda is taken (6616db0) | `src/expansionmap.cpp`, +42 / -3 | **Mends a crash and an order for files that mark a repeat after-jump** (MuseNote root cause RC47): where a jump lands, the repeat it lands in starts at the last repeat start at or before it, or the score's beginning (Maple Leaf Rag so marked ended the process); after a jump back an ending's Fine or To Coda is taken the last time that ending is played. Of the corpus as published, one score plays otherwise by design (The Fool On The Hill); no id moves | Not offered |

### 1. PAE importer crashes

- `PAEInput::CheckHierarchy` started each pass with an empty container
  stack, so content before the first measure token read `stack.back()`
  of an empty list (SIGSEGV). Each pass now starts with the layer token
  on the stack, and an unmatched closing token never pops it.
- `PAEInput::SingleLineToJson` built the data string from `end() + 1`
  when a one-line input had no space after the scoreDef (abort), and
  dereferenced past the end on a trailing space. Both are guarded; a
  line that is only a scoreDef has empty data. The `||` tautology in the
  scoreDef-end test is now `&&`, as the code comment intends.

Regression inputs: `@clef:G-2` + `@data:{=6}B` (was SIGSEGV) and `%G-2`
(was SIGABRT) now load and render.

### 2. Explicit id seed on a fresh thread

Id counters are `thread_local`, and the first object built on a thread
reseeded them randomly. A `setOptions` seed on a thread that had not built an
object yet was therefore replaced by the first object of the next `loadData`,
and that load got random ids. MuseNote's engine worker is a Dart isolate,
which can run a message on another OS thread than the one that built its
toolkit; its annotations are anchored to seeded ids. `SeedID` now marks the
thread seeded, and the first-object reseed runs only on a thread never seeded.

Regression test: MuseNote's `corelib/verovio/tool/parity/seedthread.cpp`
(toolkit built on one thread, seeded import on a fresh thread, ids compared)
fails on tb.1 and passes on tb.2.

## Verification, 2026-09-25

tb.3 against tb.2 (same toolchain, MuseNote's `tool/parity` with the
annotation-locator corpus): 2079 outputs compared, 14 differ, all declared —
the 10 Humdrum inputs (of 189) that crashed tb.2 now export, their status
file, and the 3 GABC chants (header skipped, lyrics valid UTF-8). Structural
note positions identical in every format (0 locator failures over 57,000+
notes); seeded ids deterministic on a fresh thread for 209 of 209 scores.

### 3. Missing glyph (upstream fix)

Upstream's beeeb2150, released in 6.3.0, applied as is. `Doc::GetGlyphWidth`,
`GetGlyphHeight` and `GetGlyphAdvX` asserted that the glyph exists; in a
release build the null glyph was dereferenced. 10 of the 189 Humdrum files in
MuseNote's parity corpus (Verovio's own Humdrum export of bundled scores)
crashed 6.1.1 and 6.2.0 while laying out a rest. Dropped at the 6.3.0 base
move, which contains it.

### 4. GABC lyrics as UTF-8

`GABCInput::ProcessWord` converted the lyric std::string to std::u32string
byte by byte. Regression input: MuseNote's `tool/parity/gabc/kyrie.gabc`
("eléison").

### 5. GABC header

`Toolkit::IdentifyInputFrom` recognises GABC by the `%%` line that ends the
header, but `GABCInput::Import` read the header as music. Regression inputs:
MuseNote's `tool/parity/gabc/*.gabc`; a body-only input is unchanged.

### 6. The pitch the MIDI plays

`GenerateMIDIFunctor` plays a note at its notated pitch moved by the staff's
`@trans.semi` (which the MusicXML importer sets from `<transpose>`) and by
`<octave>` lines, through a custom tuning when one is set, but keeps that
pitch private; `GetMIDIValuesForElement` reported `Note::GetMIDIPitch()`
without them. MuseNote grades a take against a note's pitch and finds the
note's MIDI events by it, so its bundled guitar score (`<octave-change>-1`)
was graded an octave above what its guide plays, and every note under an
MEI 8va/8vb line was off by an octave. The functor now records the pitch of
each note it visits, a secondary tied note included, `Doc::ExportMIDI`
passes the record through, and `Toolkit::GetMIDIPitches` returns it for
every note (a note the MIDI output does not reach keeps its notated pitch);
`GetMIDIValuesForElement` reports it. Carried because the pitch exists only
inside the MIDI functor: outside the engine it would have to be re-derived
from `Doc::ExportMIDI` and the functor's rules, and could drift from the
MIDI.

Regression test: MuseNote's `corelib/verovio/test/native/test_pitch_map_engine.cpp`
(guitar and B-flat transposition, MEI 8va and 8vb, a tie, a chord, two
parts, and the bundled "Dream (When You're Feeling Blue)"), each case also
checked against the MIDI note-ons: 8 of 12 cases fail on tb.3, all pass on
tb.4.

tb.4 against tb.3 (same toolchain, MuseNote's `tool/parity`, which now also
dumps each score's pitch map): 2288 outputs compared, 1 differs, as
declared — the pitch map of "Dream (When You're Feeling Blue)", all 71
notes 12 lower. Every SVG, timemap, MIDI, MEI and locator output is
byte-identical; seeded ids deterministic on a fresh thread for 209 of 209.

### 7. Two crashes on the way to MIDI

Two MusicXML lead sheets of a user's collection ended the process while
their MIDI or timemap was written. In the apps the engine runs inside the
app's own process, and MuseNote opens any file a user imports.

- An `<octave>` with only one of its ends. A MusicXML `octave-shift`
  started and stopped after the last note of the piece is given that note
  as its end and no start. It is not drawn (`View::HasValidTimeSpanningOrder`
  wants both), but `InitMIDIFunctor::VisitOctave` registered it, and
  `GenerateMIDIFunctor::HandleOctave` read the alignment of both ends: a
  null start was dereferenced at the first note of that staff and layer.
  The octave is now left out of the MIDI as it is left out of the drawing,
  so what sounds is still what the page shows.
- A document its own MEI reader refuses. `Toolkit::SetMidiDoc` builds the
  document the MIDI and the timemap are written from by exporting the
  loaded document to MEI and importing that, and ignored the import's
  result. A MusicXML `<part-group>` with no part in it becomes an empty
  `<staffGrp>`, which `MEIInput` refuses ("Each <staffGrp> must contain at
  least one <staffDef>"); `PrepareData()` on the empty document then took
  the first of no visible scores (an assert in a debug build; a release
  build ended with SIGSEGV). The loaded document is now played
  instead, unexpanded, with a warning. (Patch 8 has since stopped the
  MusicXML importer from leaving such a group behind. The fallback stays
  for any other document the reader refuses.)

Carried because both faults are inside the engine: neither file can be
told from a sound one before it is loaded, short of parsing it as the
engine does.

Regression test: MuseNote's `corelib/verovio/test/native/test_midi_document_engine.cpp`
(hand-made copies of what the two files had in them, each checked against
the MIDI note-ons and the pitch map): both cases fail on tb.4, all 14
cases of the target pass on tb.5.

tb.5 against tb.4 (same toolchain, MuseNote's `tool/parity`, whose score
corpus is now 2785 scores): 19930 outputs compared, 0 differ; seeded ids
deterministic on a fresh thread for 2785 of 2785.

### 8. An empty group, and a group end without a start

Patch 7 kept the process alive for a MusicXML `<part-group>` with no part
in it, but the loaded document still held the empty `<staffGrp>`: its MIDI
was played as loaded, with no repeat played out, and its own MEI export
could not be loaded again ("Each <staffGrp> must contain at least one
<staffDef>"). MuseNote's reader loads that export a second time, without
the part names, and keeps the export as the score; both were refused for
"Walking On Sunshine", one of the two lead sheets of patch 7.

- `MusicXmlInput::ReadMusicXml` now removes a group that is closed with no
  `<staffDef>` in it. The group is still built first, so the objects are
  constructed in the order they were, and every other id is as before:
  the MEI of the lead sheet differs from tb.5's by that one line, and all
  1505 other ids are the same.
- The end of a part-group that was never started popped the root group
  off `m_staffGrpStack`; the next `<score-part>` was then added to
  `back()` of an empty vector (SIGSEGV). Such an end is now passed over.

Carried because the group is built inside the importer: outside the
engine it could only be removed by rewriting the file before it is
loaded, or the MEI after.

### 9. A pedal without a start, an octave over no layer

Found by reading the MIDI functors for the fault of patch 7 a second
time. Both ended the process.

- `GenerateMIDIFunctor::VisitPedal` read the alignment of the pedal's
  start. A `<pedal>` whose `@startid` names nothing has none.
- `InitMIDIFunctor::VisitOctave` asserted that the staff the octave
  starts on has a layer, and read its number. A staff with no `<layer>`
  in that measure has none: an assert in a debug build, a null pointer
  read in a release build.

Each is now left out of the MIDI.

Regression test: MuseNote's `corelib/verovio/test/native/test_midi_document_engine.cpp`,
now five cases. On tb.5 the empty group's case fails, and the group end,
the pedal and the octave each end the process (SIGSEGV); all 17 cases of
the target pass on tb.6.

tb.6 against tb.5 (same toolchain, MuseNote's `tool/parity`, 2785
scores): 19930 outputs compared, 0 differ; seeded ids deterministic on a
fresh thread for 2785 of 2785. No score of the corpus has an empty group.

### 10. The MEI to Humdrum converter

MuseNote exports a score as Humdrum with `Toolkit::ConvertMEIToHumdrum`,
which hands the MEI to humlib's `Tool_mei2hum`. Over the 2785 scores of
MuseNote's parity corpus every export was damaged, and a score with a
chord ended the process. Eleven faults:

- **The time base.** The converter counts whole notes, the grid
  (`HumGrid`) quarter notes. `QUARTER_CONVERT`, the conversion, was
  defined empty: every note lasted four times as long as it does and
  overwrote the notes after it ("ZZZ" tokens, lost bars). It is `* 4`
  again.
- **`m_xmlidQ = 1; // for testing`.** An `**xmlid` spine was written for
  every staff, and a chord has no data slice to hang its ids on (a null
  pointer read). The option is read as given.
- **`<ending>`** was passed over by `parseSection`: every measure under a
  first or second ending was lost. It is read as a section is.
- **Clef, key signature and meter as child elements** of `staffDef` or
  `scoreDef`, which is how Verovio's own MEI export writes them, were
  not read (only the attributes were): no clef, key or meter in the
  output, and whole-measure rests with no length.
- **A measure's length** was worked out in whole numbers: 3/8 gave one
  quarter note.
- **A measure number** was read with `stoi()`, which throws on "X1" (a
  pickup bar from MusicXML).
- **`HumGrid::addMeasureLines`** read the first spined slice of the next
  measure without looking; a measure with nothing in it has none.
- **A multi-measure rest** was left empty and its time lost. It is
  written out as that many measures of rest, at most 999: the number is
  the file's own, and a few bytes can say any.
- **A tempo mark** was filed at its measure's start in the converter's
  time, not the grid's: anywhere but at the start of the score it stood
  three quarters of the way back, and overwrote what was there.
- **A syllable** was written as it came: a line break or a tab in it cut
  its line in two. It goes through `cleanVerseText()`, which now also
  takes a carriage return.
- **A note under an octave line** was written at the octave it is drawn
  in. `**kern` holds what sounds: `@oct.ges` is read first.

Carried because the converter is inside the engine: what it writes could
only be mended outside by parsing and rewriting Humdrum, which is the
converter's own work.

Still not carried by the converter, and not patched: chord symbols
(`parseHarm` is not called), the brackets of endings, `<mSpace>`, and
ties given as attributes. Some scores with two voices on one staff still
come out with a "ZZZ" token (5 of the corpus).

Regression test: MuseNote's `corelib/verovio/test/native/test_mei_to_humdrum_engine.cpp`
(15 cases; the exported text is read by the test itself, and read back
by the engine).

### 11. MusicXML octave lines

Three faults of `octave-shift` in `MusicXmlInput`, found with hand-made
files while the octave line of patch 7 was looked at again.

- A direction that names no `<staff>` was put on staff 1 of the score,
  not on the first staff of its part: the staff offset was added only
  when the direction had a `<staff>`. In any part but the first the line
  was drawn over the first part, and the notes under it, written an
  octave away, sounded there.
- An octave line waits on `m_octaveStack` for its first note. One that
  is stopped before a note comes, or still waits when its part ends,
  stayed there and took the first note of whatever came next, another
  part's too. It is removed.
- One that is started and never stopped had no end: not drawn, not
  played, with its notes written an octave away. It runs to the last
  note of its part.

Carried because the line is built inside the importer. Six scores of the
parity corpus have octave lines; none has any of the three faults, and
none of their outputs changed.

Regression test: `test_midi_document_engine.cpp`, three new cases (ten
subcases), each checked against the MIDI note-ons, the pitch map and
whether the line is drawn.

### 12. What the Humdrum reader and the converter throw

humlib reads numbers with `stoi()` and the like, indexes its lines by
spine, and catches nothing. An exception that leaves the engine ends the
process: the apps run it in their own.

- `HumdrumInput::Import` caught a `char *` only. The reader goes on with
  a file it could not parse (a line with the wrong number of fields) and
  then throws `std::out_of_range`. The import now fails.
- `Toolkit::ConvertMEIToHumdrum` caught nothing. A verse numbered
  "chorus" threw `std::invalid_argument`. It now gives no Humdrum, and
  says so in the log.

Not guarded, because the apps cannot reach them (MuseNote pins the input
format, and binds `convertMEIToHumdrum` only): the converters in
`Toolkit::LoadData` for `musicxml-hum`, MuseData and EsAC input, and the
one in `Toolkit::GetHumdrumBuffer`.

Regression test: `test_mei_to_humdrum_engine.cpp`, two of its cases.

### 11, amended. Octave lines on a part of several staves

The review of patch 11 found two faults in it and one older than it.

- A line that waits for its first note was taken away by the stop of
  another staff's line: the stop matched it by its number, and neither
  has one. A piano part with the left hand's 8vb written before the
  right hand's stop kept the left hand's notes an octave off with no
  line over them (tb.6 drew a line in the wrong place). A waiting line
  now keeps the staff its direction names (`@staff`, set when it is
  built), and only the stop on that staff takes it away.
- A waiting line took the next note read for its start, whatever its
  staff, while the notes written an octave off are those of the staff
  the direction names (`m_octDis`). It starts on the first note of that
  staff.
- A line that is never stopped was ended on `m_ID`, what was read last:
  not always a note, and not always in the score (a rest that is not
  shown). It ends on the last note of its staff.

Regression test: `test_midi_document_engine.cpp`, two new cases (three
inputs), and the "ends in its own part" case now looks at the note the
line ends on.

### 13. The Humdrum export, after its review and its device test

Patch 10 made the export hold a score's notes. Its review, and MuseNote
reading its own exports back on a device, found what was still wrong
around them.

- **A repeat's start.** Only `measure/@right` was read, and of it only
  `end`, `rptend` and `invis`. Verovio's MusicXML importer writes the
  start of a repeat as `left="rptstart"` on the measure it starts with
  (1322 of the 2785 scores of the corpus have one): it was lost, and
  read back the repeat went to the beginning. What was left, a repeat
  end after a repeat end, is what patch 14 is about: of the 2785 scores
  exported by tb.7 and read back, 321 ended the process. A repeat sign
  at the left of a measure is now the barline that closes the measure
  before it; `rptstart` and `rptboth` are read at the right too.
- **A multi-measure rest's barline.** Patch 10 writes such a rest out
  as that many measures, and each got the measure's barline: three
  repeat ends for one. Only the last has it.
- **The key on `<scoreDef><keySig sig>`** was read (patch 10), then
  written over with an empty key by `processKeySig`, which builds a key
  from `<keyAccid>` children and found none. MuseNote's own scores say
  their key there: D major came out in C. And `@keysig`, MEI 4's and
  5's name for `@key.sig`, which Verovio writes for a score that came
  as ABC, was not read.
- **A change of key or of meter after the start**, given for the whole
  score (a `<scoreDef>` with no `<staffDef>`: 293 scores of the corpus
  change one or the other), was not written. It is written for every
  staff in the measure it starts, after the barline of the measure
  before. Before that barline a reader takes a new meter for the
  measure that has just ended: Verovio's own then drops a whole-measure
  rest of the new meter (seen on seven scores while this was built).
  Two members of the converter keep the change until that measure is
  read (`include/hum/humlib.h`).
- **Hairpins.** One that ends in a later measure read the meter unit
  past the end of the vector that holds it (the index went on with the
  measures; the vector is by staff). One that ends after the last
  measure dereferenced the end of the measure list. One with no
  `@tstamp` threw from `stod()` and the whole conversion was lost.
- **`Convert::base40ToKern` called `exit(1)`** on an octave out of all
  range, which ends an application. It throws, and patch 12 catches.
- **A whole-measure rest with no meter known** was written `1%0r`, of
  no length, and its barline was lost. It is a whole note.

Still not carried: the brackets of first and second endings and jumps
(D.C., D.S., coda), so a score with them is read back with every
measure once or with the repeat alone; chord symbols; double barlines;
ties given as attributes; a dynamic, a tempo mark and a hairpin's ends
are placed at the start of a measure; a change of key or meter given
for one staff alone is still written before the barline; a key spelled
`sig="mixed"` or a meter count that is no number (`3+2`) loses the
conversion or part of the measure.

Regression test: `test_mei_to_humdrum_engine.cpp`, seven new cases.

### 14. A repeat end after a repeat end

`ExpansionMap::GenerateExpansionFor` makes the order of play from the
repeat barlines of a score that has no `<expansion>`: at each repeat
end it moves the measures since the last repeat start into a new
section. After a repeat end it kept that start. A second repeat end
with no repeat start before it then asked for a section in front of a
measure that had already been moved: `Object::InsertBefore` asserts,
and with assertions off inserts at index -1, eight bytes before the
array of children (a heap overflow each time, by AddressSanitizer).

Three bars, `C :| E :| G`: an ABC file ended the process, an MEI or a
Humdrum file was loaded and played without its second bar. MusicXML is
not affected: its importer writes the expansion itself. ABC tunes often
leave a repeat's start out; MuseNote's composer can write the pattern;
and tb.7's Humdrum export wrote it for one song in nine.

After a repeat end the next range starts with the next measure, and
`CreateSection` makes no section of measures that are in one already
(one repeat end written on both of the measures it stands between).

Where such a repeat goes back to: tb.8 had it repeat from where the
last repeat ended (`C :| E :| G` as C C E E G; one of the two readings
the ABC standard allows a player). `MusicXmlInput::CreateExpansion`
reads the same signs as back to the last repeat start, or the
beginning, with what was repeated on the way played once more
(C C E C E G), so a score played one way from MusicXML and another from
its own Humdrum or ABC: 12 of 145 scores of the corpus with plain
repeats differed after a round trip. Since tb.9 the generated expansion
follows the importer's rule: the sections made since the last repeat
start are kept, a repeat end plays its own section, those again, and
its own once more, and a repeat start puts them aside.

Carried because the expansion is made inside the engine as a score is
loaded: outside it, the pattern could only be found by parsing every
format the engine reads.

Regression test: `test_midi_document_engine.cpp`, two new cases (MEI,
ABC, Humdrum).

tb.8 against tb.6 (same toolchain, MuseNote's `tool/parity`, 2785
scores): 19930 outputs compared, 0 differ; seeded ids deterministic on a
fresh thread for 2785 of 2785. (As tb.7 against tb.6: the gate's scores
are MusicXML, whose expansion the importer writes itself, and none has
an octave line of the kinds patch 11 mends.)

Measured apart, over the same 2785 scores, each exported to MEI and that
converted:

- The text read as it is written (the kern reader of tb.7's check, and
  the engine's own reader with `expandNever`): as on tb.7. All convert,
  none ends the process, 2716 hold every note at its place and pitch, 5
  hold a "ZZZ" token, 1 cannot be read; read back by the engine 2621
  play the same notes.
- The text read back the way an application opens a file, repeats
  played out: none ends the process (321 on tb.7, SIGSEGV); 1677 play
  exactly what the original plays (1266 on tb.7); 946 play another
  number of notes (endings and jumps are not carried), 156 differ
  otherwise, 1 is refused. 1029 exports hold a repeat's start (none on
  tb.7).

### tb.9: the amendments of patches 11 to 14

From the review of tb.8, which found nothing wrong in what tb.8 changed
and seven things around it.

- **Patch 14**: the rule for a repeat end with no repeat start (above).
- **Patch 11**: `m_octDis` holds, for each staff of the score, the
  octave its notes are moved by; an octave-shift that names a staff the
  score does not have (staff 2 in a part of one staff) wrote past its
  end, a heap overflow older than these patches. Such a direction is
  passed over. And a stop with no number matched every open line of the
  part with no number, so that on a piano part it ended the other
  hand's line too, on a note of the wrong staff. A stop is first of all
  for its own staff's lines; only when that staff has none open is it
  taken for another staff's line with the same number, as before.
- **Patch 13**: a key of no sharps and no flats is written (`*k[]`):
  left unsaid after another key, that key stayed in force for a reader.
  A key that is no number (`@key.sig="mixed"`, and since patch 13
  `@keysig` too) threw from `stoi()` and lost the conversion; it is left
  out. A second `<scoreDef>` at the same time as the first (Verovio
  writes one in the section, before the first measure) cleared what was
  known of every staff, and each note after it looked its staff's
  transposition up in an empty vector: the answer was right only while
  the memory was still there. What is said for the whole score is
  cleared; the staves stay. A hairpin's count of measures is checked
  before it is cast to `int`.
- **Patch 12**: `HumdrumInput` takes a syllable's connectors off its
  ends and then read and popped the last character of what was left;
  for a syllable that is a hyphen and nothing else that is an empty
  string.

Known, not changed: a never-stopped octave line that starts on a rest
with no note after it on its staff gets an end before its start, and
with two voices it ends on the last voice's note; a repeat sign at the
left of a measure replaces a final barline on the measure before; in a
generated expansion the measures under `<ending>` elements outside a
repeated range are not played (upstream); `MusicXmlInput` gives the
parts after the first no change of key after the start (upstream).

tb.9 against tb.6 (same toolchain, MuseNote's `tool/parity`, 2785
scores): 19930 outputs compared, 0 differ; seeded ids deterministic on a
fresh thread for 2785 of 2785.

Measured apart as for tb.8, over the same 2785 scores. The text as it
is written: as tb.8, score for score (2716 exact). Read back the way an
application opens a file: none ends the process; 1700 play exactly what
the original plays (1677 on tb.8): 24 more, and one fewer, a score with
first and second endings, which the export does not carry, that had
matched under tb.8's rule by chance; 922 play another number of notes,
157 differ otherwise, 1 is refused.

Native tests (`verovio_engine_tests`, 52 cases): on tb.8 47 pass, 4
fail and 1 ends the process (the octave line on a staff the score does
not have); all 52 pass on tb.9. 7 deliberate breaks of the amendments'
lines, each caught by a case. Not tried, because what they bring back is
undefined behaviour that a case cannot hold without a memory checker
(the review saw each with AddressSanitizer): the staff out of range,
the empty syllable, the hairpin's count.

Native tests (`verovio_engine_tests`, 46 cases): on tb.7 36 pass, 6
fail and 4 end the process; all 46 pass on tb.8. 25 deliberate breaks
of the lines of patches 13 and 14 and of the amendment: 24 caught by a
case each time. The 25th (CreateSection without its guard) is undefined
behaviour: it ended the process in two runs and passed in one. Not
tried, for the same reason: the hairpin's index read past the end of
its vector, which the review saw with AddressSanitizer.

tb.7 against tb.6 (same toolchain, MuseNote's `tool/parity`, 2785
scores): 19930 outputs compared, 0 differ; seeded ids deterministic on a
fresh thread for 2785 of 2785.

The gate does not look at the Humdrum export, which patch 10 changes for
every score. Over the same 2785 scores, each exported to MEI and that
converted: all convert and none ends the process; 5 still hold a "ZZZ"
token. The text, read by a kern reader written for this check (not the
engine's), holds every note as written, at its place and pitch, for
2716 (the order the measures are played in was not looked at: see
patch 13); 68 differ
(about half of them by grace notes and arpeggios, which that reader
does not time as the engine plays them; the others by two voices on one
staff, by tuplets, most of them nested wrongly in the source, and a few
more) and 1 cannot be read (its spines change in number with no split
written). Read back by
the engine's own Humdrum reader, 2620 play the same notes at the same
places, 164 do not, and 1 is refused. On tb.6 every one of the 2785 was
damaged.

Native tests (`verovio_engine_tests`, 35 cases): on tb.6 17 pass, 15
fail (two of them by an exception, which in an app ends the process)
and 3 end the process; all 35 pass on tb.7. 24 deliberate breaks of the
patches' lines, each caught by a case.

tb.2 against tb.1 (same toolchain): 972 outputs compared, 0 differ; the
fresh-thread seeded import matches on 3 of 3 scores (0 of 54 notes matched on
tb.1).

tb.1 against `version-6.2.0`:

- 209 MusicXML and MEI scores: SVG, timemap and MIDI byte-identical to
  `version-6.2.0`, so no note id and no pitch changed.
- 86 PAE inputs (the 78 in `doc/tests/pae` plus 8 regression inputs):
  none crash. Every output the unpatched engine produced is identical
  apart from the MEI export timestamp, except the one-line form noted
  above.

### tb.10: patches 15 to 17, and the amendments of patches 10 to 14

From two independent reviews of tb.9, each finding run again by a second
reviewer, and from the work on the Humdrum export's order of play.

**15. ABC repeats.** tb.9 made one rule for a repeat end with no start
(back to the last repeat start, or the beginning: `C :| E :| G` as
C C E C E G) and gave it to every format the engine works the order out
for. ABC has a rule of its own (ABC 2.1, 4.8): such an end goes back to
the beginning of the tune, or to the latest double bar or end of a
repeated section. Tunes are written "A :| B :|" and mean A A B B, which
tb.9 played A A B A B. `ABCInput` now writes the start that is meant on
the measure it stands before (`left="rptstart"`), so the tune plays the
same from its MEI, where the generated order has the one rule. And the
same section says `::`, `:|:` and `:||:` are one sign: `:|:` lost its
start (`SetBarLine` returned a repeat end as soon as the character
before the `|` was a colon) and `::`, with no `|` in it, was no bar
line at all, so that the measures on either side of it were one
measure. `::` is what MuseNote's own ABC export writes. Third, a field
value of white space only (`w: `) was read one byte before its start.

Of the 194 ABC files of MuseNote's parity set, 8 change (all of them
MuseNote's exports of MusicXML songs): three hold `::`, and five hold a
repeat end with no start after a repeat end or a double bar. For four
of those five the tune is now shorter than its MusicXML original, which
means the beginning: the export, not the reader, is to say that start,
and MuseNote's `AbcSerializer` does from the same day.

**16. The cost of an order of play.** Every time a section is played
again `ExpansionMap::Expand` copies its elements, and
`AddExpandedIDToExpansionMap` lists each copy with all the others: a
section played k times costs k times k. tb.9 brought the rule above to
three more formats, and with it what MusicXML always had: N repeat ends
in a row with no start are N(N+3)/2 sections. A Humdrum file of 200
such bars (1.6 KB) took 29 seconds and 970 MB for its timemap; one
MusicXML measure with `times="2500"` took 1.3 GB, and
`times="100000000"` never came back from `CreateExpansion`.
`Doc::ExpandExpansions` now counts, for each section the order names,
the times it is named, squared, by the number of its elements, and
does not follow an order that comes to more than 1,000,000: the score
is played as written, once through, with a warning. `MusicXmlInput`
reads a repeat's `times` as at most 100. The dearest of the 2,785
scores of the corpus comes to 29,977 (Piano Man; first written here as
23,009, which no run gives), and no section of any is played more than
6 times. Not counted: an `<expansion>` named
inside another.

**17. A clef for a staff the part does not have.** `ReadMusicXmlAttributes`
looked the staff up and asserted it; without assertions the null staff
was kept for the clef's place, and the load ended the process. A file
that is valid MusicXML does it too: a part whose `<staves>2</staves>`
and second clef come in a later measure. The clef is passed over with a
warning (the part's second staff is not there either way).

**Amendments.**

- **Patch 10**: `HumGrid::cleanTempos` copies a tempo mark to every
  voice of its slice. A voice the measure before had and this slice has
  no place for (a staff with an empty `<layer>` before the one with the
  notes, as the Humdrum reader writes for a voice that rests through a
  measure) is a null pointer in the slice, and was read: a tempo mark in
  the next measure ended the process (084f2f47f). Checked in both loops;
  only the second is reached by a tempo mark today (the first finds the
  mark in the first voice it looks at).
- **Patch 11**, octave lines (de66ee4e0): a line ended on the note read
  last, whatever its staff, so that with the other hand's notes read in
  between it ran on over a note that is not under it, and that note was
  played an octave off; it ends on the last note of its own staff (the
  importer now keeps that for each staff). A stop taken for another
  staff's line ended the line and set only the stop's staff back: the
  line's own staff stayed written an octave off to the end of the part.
  A stop whose number one open line has, and only one, is for that line
  whatever staff it is written on. `type="continue"` was read as the
  start of a second line. No object is built that was not built before;
  in a part of one staff a line ends where it did.
- **Patch 12** (c8fb8b5cd): a `**vvdata` token is split at its spaces,
  each word a verse of its own; the words after the first had no token
  (`vtoks[j]` past the end), and a token of one space left no text while
  `vtext[0]` was read. Both ended the process.
- **Patch 13** (084f2f47f): the key of a transposing staff is written as
  it sounds, as its notes are. The written key's count and the
  transposition's fifths were added without their signs: a B-flat
  instrument written in two flats came out with none (said aloud as
  `*k[]` since tb.9), one written with no flats with no key at all. Of
  the 31 scores of the corpus with a transposing staff, 17 change: 12
  gain a key line, 5 have another key token.
- **Patch 14** (26069d6fa): a score with no `<section>` (nothing after
  its definition, or an `<ending>` that stands alone) ended the process
  when its timemap or MIDI was asked for (`assert(section)`, then the
  null section read). And a repeat end at the left of the first measure
  made a section of that measure alone, played it twice, and lost the
  repeat after it.

Known, not changed: from MusicXML a repeat sign written on the other
measure (a backward repeat at the left, a forward one at the right) is
drawn and not played, or read as the opposite sign; with a generated
order an MEI of more than one `<section>` gets no repeats at all; a key
or meter change after the start is written in the export as it is
written, not as it sounds, for a transposing staff; an octave line's
stop that has a number is still taken by a line of its own staff with
another number when that is the only open one there. The unpaired-ends
ceiling is a count, not a measure of memory: an order within it can
still be large for a score of many thousands of elements.

tb.10 against tb.9 (same toolchain, MuseNote's `tool/parity`, 2785
scores): 19930 outputs compared, 8 differ, the 8 ABC files above (their
MEI in the locator set); every score from MusicXML, MEI, Humdrum, PAE
and GABC is byte-identical; seeded ids deterministic on a fresh thread
for 2785 of 2785.

Measured apart as for tb.9, over the same 2785 scores. Read back the
way an application opens a file: as tb.9 score for score (1700 play
exactly what the original plays, 922 another number of notes, 157
differ otherwise, 1 is refused; none ends the process; 5 give the
comparison no verdict on either tag, the converter printing text of its
own into their output). The text as it is written: as tb.9 for 2768.
Of the 17 that differ, all with a transposing staff, 11 hold one line
more (a key that had none), 5 have another key, and one loses its key
line (Superstition: six flats written for a B-flat instrument are eight
at concert pitch, which the converter has no key for).

Native tests (`verovio_engine_tests`, 66 cases; 52 on tb.9): all pass,
and all pass under AddressSanitizer with no report. 36 deliberate
breaks of the lines of this tag, 35 caught by a case (five of them by
ending the process); the 36th is the first of the two null checks in
`cleanTempos`, which no tempo mark reaches today.

### 18. The sound of a MusicXML note that has no accidental written (tb.11)

`MusicXmlInput::ReadMusicXmlNote` never read a pitched note's `<alter>`. A
note with no `<accidental>` was given the sound the importer believed it
had: the key and the accidentals of the bar, of which it holds one set for
the whole score. Four things followed.

- **A part after the first** was read under the key it began in: a change
  of key after the start is read from the first part only. Every note of a
  later part on a step the change moves was played a semitone off. No score
  of the corpus has this; a file a user imports can.
- **A tie over a barline lost its accidental.** The carried accidentals are
  set back at each barline, so an F sharp tied into the next bar, written
  there without a sign, was read as F. The tie then found no note of its
  pitch: it was left without an end and not drawn, and the held note was
  struck again a semitone off (630 notes in 236 scores of the corpus).
- **An accidental was carried to every octave, staff and voice** of the
  part: the importer keeps one per step (115 notes in 45 scores).
- **A sound the file gives by `<alter>` alone** was never seen: the note
  was played as the key has it (2211 notes in 187 scores; 811 of the 2656
  songs write no `<accidental>` at all).

Measured note by note, each note's engine pitch (the pitch map) against its
file's `<step>`, `<alter>`, `<octave>` and the part's transposition: 2971
of the pitched notes in 407 of the 2765 MusicXML scores of the corpus, and
2511 in 377 of the 2656 songs users have. (Of the 429211 pitched notes of
the corpus, 1095 are not in the pitch map on either engine and were not
compared: 611 in three scores whose later parts the engine does not hold,
484 in 35 others.) By route: the four above, 5 notes in 2 scores after a
change of key the importer misses in the first part itself, and 10 notes
at a sign that the importer does not know or that says another sound than
its `<alter>` (My Prayer and Nobody's Perfect, below).

**What the patch does.** Where a note has no `<accidental>`, the importer
still builds one `<accid>` for each accidental it carries for the note's
step, as before. Each is now made from the file's sound instead of the
carried one when the two would not play the same key: the `<alter>` is
read (none is a natural), and where its number of semitones differs from
the carried accidental's, the `<accid>` gets the `accid.ges` and the glyph
name a carried accidental of that sound would have given. Where they play
the same key the note is written exactly as before (so a quarter-tone sign
carried through the bar keeps its own glyph). What the bar carries is not
changed by it: the next note with no sign is compared with the same
carried accidental.

**Only an `<alter>` the engine plays exactly is taken**: a whole number of
semitones the importer has a sign for (-2 to 2). For a quarter tone, for
three flats or sharps, and for a text that is no number, the accidental
the importer makes is played as a natural, which is further from the file
than what is carried: such a note is left as tb.10 read it. (The form
first built took these too; its review found the 29 combinations where
that moved a note away from its file. No file of the corpus, the songs,
the scales or MuseSync's starter songs has such an `<alter>`: the values
there are 1, -1, 2 and -2, counted over every file.)

**A natural is written out** (`accid.ges="n"`, glyph name
`accidentalNatural`), although the engine plays a note with no accidental
as a natural anyway. MuseNote reads the engine's MEI export again through
its own `engineInputOf` (an editable copy of a score, the MEI and MusicXML
exports), and that reading gives a note with no gestural accidental the
bar's or the key's. A first form of this patch wrote nothing for a
natural: 99 scores and 915 notes of the corpus were then played
differently in a copy or an export than in the reader (measured by the
review of that form on 2026-10-12; a deliberate break that brings the form
back fails three cases). With the natural written out it is 1 score and 2
notes, the same two as on tb.10 (below). This is the form tb.9 already
writes for a natural it carries.

**No object is built and none removed**, so no id moves. The patch adds no
`new`, no `AddChild` and no removal; the loop runs once for each entry of
the same list as before (over a copy of each entry, where it ran over a
reference); what it calls builds no `Object`. Measured: the ordered list
of every `xml:id` of the MEI export is the same on tb.10 and tb.11 for all
2785 scores (2304293 ids) and for the 2656 songs (2280803 ids), and the
pitch map and the timemap name the same notes.

Carried because the sound of a note is fixed while the engine reads the
file: after it, nothing outside the engine can tell a carried accidental
from a written one, and a tie that found no end is already lost.

**Declared change**, tb.10 against tb.11, the 2785 scores of the corpus,
each loaded with `{"xmlIdSeed":1}` in a process of its own, and its MIDI,
timemap, pitch map, MEI export (without its timestamp) and the SVG of
every page compared byte for byte, by the builder and again by its
reviewer with scripts of their own:

- 2378 scores are identical in all five.
- 407 differ in MIDI, pitch map and MEI, all three in each of them; 222 of
  those also in the SVG. The timemap differs in none. No score loads on
  one engine and not on the other, and none has another number of pages.
- MEI: 2968 `<accid>` lines and 507 `<tie>` lines differ; no line is added
  or removed and no other line differs. None of the changed `<accid>`
  lines has a written accidental (`accid=`). By `accid.ges` before and
  after: none to flat 951, none to sharp 738, flat to natural 678, sharp
  to natural 464, natural to flat 61, flat to sharp 38, natural to sharp
  18, none to double sharp 12, sharp to flat 7, flat to double flat 1. Of
  the ties, 490 gain an end, 10 lose theirs and 7 end on another note.
  Over the whole corpus, of 34529 ties, those with no end go from 3517 in
  475 scores to 3037 in 286.
- Drawing: 244 of the 3376 pages differ, in 222 scores (page 1 in 208 of
  them). Each of the 244 holds a tie that the MEI changes. On 229 only the
  tie curves differ; on 13 the tie curves and the places of what stands
  around them (a tie takes room); 2 are the pages named next. No
  accidental is drawn that was not, and none is taken away.
- Ids on the pages: the same, in order, on every page but 2 (God Put a
  Smile Upon Your Face page 2, Money, Money, Money page 1). On each of the
  two, one id differs, and it is no id of the document: the text of a
  volta bracket's number, a `Text` the engine builds each time it draws
  the bracket (`View::DrawEnding`). It is in neither the MEI, the timemap
  nor the pitch map, and it is another id every time the page is drawn, on
  tb.10 as on tb.11. It takes its number from the counter all ids come
  from, and that counter stands elsewhere because of a tie: before a page
  is drawn the engine lays out every page that a tie of its first and last
  bars reaches, and laying out builds objects.
- The Humdrum export of the 407 scores differs in 403 (4 cannot be
  exported and read back on either engine). A kern note says its sound, so
  the export now says the file's; read back, 655 more natural signs are
  drawn than from tb.10's export (the Humdrum reader draws a natural where
  a note goes against the key), and a sharp or flat given by `<alter>`
  alone is written hidden. The pitches read back agree with the direct
  load exactly as often as on tb.10 (399 of 403).
- Among the 407 are 30 of the 103 scales MuseNote generates itself (460
  notes): every harmonic and melodic minor, the chromatic scales and the
  four G sharp minor files. Its generator writes `<alter>` and never
  `<accidental>`.

The wrong notes, tb.10 to tb.11: corpus 2971 in 407 scores to 3 in 2; the
songs 2511 in 377 to 3 in 2. The three that stay are notes that have an
`<accidental>` (see "Known and left").

MuseNote's reading of the engine's own export: every score's MEI export,
through `engineInputOf`, loaded again, its pitch map against the direct
load's. tb.10: 1 score, 2 notes. tb.11: 1 score, 2 notes, the same (My
Prayer, bars 3 and 7). The export loaded again as it is, which is what the
reader does: 0 scores on both.

MuseSync takes its game notes from the pitch map. 3 of its 24 starter
songs change: dont_speak 28 notes, unforgettable 1 note and 1 tie,
waltz_of_the_flowers 1 note. The other 21 are byte-identical in MIDI,
timemap and pitch map.

**Where the change is no improvement.** Four bars of the collection, each
a place where the file itself says two things:

- Three bars tie two notes of different sounds (ties written for slurs, or
  a wrong `<alter>`): Skyfall bar 38, You Know I'm No Good bar 9,
  Unforgettable bar 26. tb.10 read the second note as the first and held
  it; now it is struck as the file gives it, and a tie is ended elsewhere
  or left open. `MatchTies` is not changed by this patch.
- Nobody's Perfect bar 73: a C written with a sharp whose `<alter>` is -1,
  and seven C after it with the same `<alter>` and no sign. tb.10 played
  all eight as C sharp, the sign carried; now the first is C sharp, by its
  sign, and the seven are C flat, by their `<alter>`. The chord around
  them (A, G, A) makes the sharp the likelier truth: the file's `<alter>`
  is wrong there.

The other 14 of the 17 ties that lose their end or end on another note are
improvements: a tie that tb.10 had ended on a wrong note many bars on now
ends on the next bar's note (Money, Money, Money bars 23 to 28), or a tie
its file never ends is let go where tb.10 had ended it bars later on a
note it read wrong.

**Known and left.**

- *Heard, not shown.* The page is drawn from the `<accidental>` elements,
  and this patch draws nothing more. 2211 notes in 188 scores of the
  corpus (1753 in 158 of the songs) have an `<alter>` that the page as the
  file writes it does not show: 2183 against the key alone, 25 against an
  accidental written earlier in the bar, 3 at a tie. (The reviewer's own
  model of the page counts 2215 in 189 and 1755 in 159.) tb.10 played all
  but 2 of them as that page reads, against the file; tb.11 plays them as
  the file says, and the page is as it was. Showing them is the next step,
  outside the engine. Of the 1755 in the songs, 1261 are in 82 songs that
  write no `<accidental>` at all, and 494 in 77 songs that do write some:
  there either the page or the `<alter>` is wrong, and only Nobody's
  Perfect has been judged by ear.
- *A file that leaves `<alter>` out and counts on the key* is now played
  in naturals. That is MusicXML's own rule, and no song of the collection
  was found to count on the key, but for such a file it is a change. Held
  by a test.
- *A note with an `<accidental>` is read by its sign, as before, not by
  its `<alter>`.* Three notes of the corpus stay wrong by their file for
  it: Nobody's Perfect bar 73 (above), and My Prayer bars 3 and 7, a B
  with `<accidental>double-flat</accidental>` and `<alter>-2`.
  `double-flat` is no name of MusicXML's (it is `flat-flat`) and the
  importer does not know it: the note gets an `<accid>` that says nothing
  and is played as B natural, on tb.10 and on tb.11. Taking the `<alter>`
  for a note whose sign gives no value was weighed and left out: 2 notes
  in 1 score, and a wrong `<alter>` beside a sign exists (Nobody's
  Perfect). Held by a test, so that a change of it is seen.
- *A double sharp given by `<alter>` alone* is written `accid.ges="ss"`
  with the glyph name `accidentalSharpSharp`, where a written double sharp
  is `accid="x"`. Nothing is drawn from it today; whoever draws it must
  write `x`, or two sharps are drawn.
- *The key signature drawn for a later part.* A part in another key than
  the first, or a change of key in one part alone, is still drawn with the
  first part's signature after a change. The sound is right since this
  patch; the drawing needs new objects.
- *`ConvertAlterToAccid`* has `2` twice in its table and no `3`: a triple
  sharp given by `<alter>` alone is not known and the note keeps what is
  carried (upstream).
- *Found beside it, in the same function, older, and not mended here:* a
  `<chord/>` on the first note of a layer ends the process (an empty stack
  is read), a rest whose `<display-octave>` is no number ends it too (an
  exception nothing catches), and a note before a part's first
  `<attributes>` reads one past the end of the octave-line table. For the
  next tag.
- *The move to 6.3.0.* This patch does not simply drop there. Upstream
  reads `<alter>` but writes no `<accid>` for a natural, and MuseNote's
  reading of an MEI would give such a note the key's accidental back (the
  99 scores and 915 notes above). Before that move either that reading
  stops filling in the key on an engine export of MusicXML, or the written
  natural is carried on. (Upstream as read on 2026-10-12.)

Regression test: `test_midi_document_engine.cpp`, 24 new cases.

Native tests (`verovio_engine_tests`, 90 cases; 66 on tb.10): all pass, in
one process and each in a process of its own, and under AddressSanitizer
with no report. 26 deliberate breaks of the lines of this patch, each caught by a case
(the 19 of its builder and the 17 of its reviewer are among them, in the
form the final lines take). Under AddressSanitizer 150 scores of the corpus (75
the patch touches, 75 it does not) were loaded, drawn, played, exported
and read back, one process each: no report. 1670 hostile files of the
reviewer's: nothing new in the changed lines.

Parity gate, tb.10 against tb.11: 19930 outputs, 2257 differ. They are
the MIDI, the pitch map and the MEI of the 407 scores, their two locator
exports, and the page of 222 of them: the same 407 and the same 222 as
measured above, and nothing else. No timemap differs. Seeded ids on a
fresh thread: the same for 2785 of 2785.

Measured apart as for tb.10, over the same 2785 scores. Read back the
way an application opens a file: as tb.10 score for score, verdict and
number of notes (1700 play exactly what the original plays). The text
as it is written: as tb.10 but for 5 of the 407 scores, whose exports
already differed from their score and now differ in other notes.

### 19. The order a score is played in

Up to tb.11 the export held each measure once, in the order the measures
stand in, with its repeat signs. The order they are played in was not
written: first and second endings, D.C., D.S., coda and fine. Read back,
such a score was played once through, or with its repeat signs alone. Of
the 2785 scores of the corpus, each exported and read back with its
repeats played out, 1700 played what the original plays; 924 played
another number of notes, 160 differed otherwise and 1 was refused.

Verovio's MusicXML importer keeps the measures in `<section>` and
`<ending>` children of the score's one `<section>` and says the order
with an `<expansion plist>` of their ids. The converter passed the
`<expansion>` over ("Don't know how to process section/expansion").

In Humdrum the order is a label where each part starts and one list of
the labels. The converter now writes both, at the start of the first
measure it makes of each child:

- A section is named with letters (A to Z, then AA, AB). An ending is
  named with the letters of the section before it and its place among
  that section's endings (A1, A2): Verovio's Humdrum reader takes a label
  that ends in a number for an ending only when the label with no number
  before it is its start, and passes over any other such label.
- What an ending's bracket says is written as the text of its label
  (`!LO:TX:t=1, 2`, a line right above the label) when it is not that
  number.
- An ending with no section before it is named as a section: played in
  its turn, with no bracket.
- A child gets a label when it holds a note or a rest. One the
  converter makes no measure of gets none, nor does one whose measures
  hold nothing (no staff, or a tempo mark and nothing to play), and the
  list leaves it out. A reader drops a section with nothing in it: with
  a label for it, the read-back was exported again with no label at
  all, because the list named a section that was not there. A list that
  names a label that is not there is not followed by a reader.
- With no list to write, no label is written. Labels with no list keep
  Verovio's reader from playing the repeats at all ("An expansion cannot
  be generated with more than one section").
- The list and the labels are written in the first spine as a tempo
  mark is, which the converter's grid copies into every other spine; the
  text of a bracket is a layout line in the first spine alone.

**The text of a bracket and two voices.** The grid writes a label in
one voice for each staff, whatever the notes around it are in: where
the measure before a label ends with a staff in two voices, it joins the
voices before the label (`*v *v`) and parts them again after it. A
layout line it made as wide as the notes around, so the text of a
bracket stood before the join; a reader gives it to the join, and shows
the ending's count in its place (in Olsen-Banden a bracket that says 2
came back saying 1). `HumGrid::addNullTokensForLayoutComments` now
leaves a layout line that stands before a label or a tempo mark in one
voice, so the join comes first and the text stands right above its
label. Words on a note in the middle of two voices keep the two voices
around them, as before.

The same joining is why the barline before a label can have fewer
fields than on tb.11: in 8 exports of the corpus a barline has another
number of fields in its staves than on tb.11 (26 barlines: An_die_Musik,
Caruso, Cry_Me_A_River, El_dia_que_me_quieras, Ma_Cherie_(simple),
Nyan_Cat, Olsen-Banden, Spain). The notes, their order and what is
played are the same.

**A measure with nothing in it.** A `<measure>` in which the converter
finds no staff (or none that the score has, patch 22) makes a measure
of the grid with no line in it, and the grid cannot write one: it left
out the barline of the measure before it, so that the two measures
around it came out as one, and for a score that ends with such a measure
it looked for the last line in a list with nothing in it. Such a
measure is now taken out of the grid before it is written, and the score
then ends with the barline of the last measure that holds something.
Three exports of the corpus show it (a measure of an `<mSpace>`, which
the converter does not know). All_Through_the_Night ends with one: its
export ended with a line of fewer fields than its spines and was refused
when read back, on tb.11 and with these patches as first built; it is
read back now and plays the same. In Fatback and Green_Onions a section
starts with one, after a repeat (in Green_Onions it holds a change of
clef, which the grid moved out of it): the label stands in that measure,
so it is no longer one with no line, and the barline before it with its
repeat sign, which tb.11 loses, is written.

Nothing is written, and the export is as before, for: a score with no
`<expansion>` (MEI, ABC and Humdrum imports with no labels, and the
scores made in MuseNote's own editor, which puts `<ending>` beside loose
measures); two `<expansion>` elements; a measure, an `<app>` or a
`<staff>` beside the sections; a list that names what is no child of the
section; an `<expansion>` in a section that is not the score's one; and a
score in which the converter finds no staff.

One more change, for what the text of a bracket goes through: a carriage
return in the words of a `<dir>` (it gets past the XML reader as a
reference) ended the line of its layout parameter for whoever reads the
file. It is a space now, as a line feed is.

The label is written as a tempo mark is, and tb.11 already carries the
crash fix that needs (`HumGrid::cleanTempos`, two null checks): a staff
with a layer that holds nothing before the layer with the notes, which
the reader writes for a voice that rests through a measure.

**This patch is not to be shipped without patch 21.** With the converter
change alone, a section that starts between two whole-measure rests is
folded away by the reader, the list then names a section that is not
there, and nothing of it is followed. Measured (the exports of patches
19, 20 and 22 read back by tb.11's reader, 2785 scores): 2613 play what
the original plays where 2619 do with patch 21; one score that matches
on tb.11 (Early_Mornin_Rain) no longer does; 9 scores lose an ending.

Still not carried: the order of a score with no `<expansion>` (the
engine's own generated order has faults of its own with endings, patch
14's "known"); an `<expansion>` under an inner section; a bracket that
says nothing (the reader shows the ending's count: 8 scores of the
corpus); the shape of a bracket's end.

Known, and left: the export writes a list of whatever length the file
gives, and Verovio's Humdrum reader stores a long list in quadratic time
(`PlistInterface::AddRefAllowDuplicate` copies the whole list for every
reference: a hand-made MEI of 120 KB with 40000 references exports to a
file that takes 3.6 s to load, measured by the review). The list is not
followed at that length (patch 16), so the time buys nothing. Hostile
input only; the cause is in `src/plistinterface.cpp`, which is being
mended apart from these patches.

Regression test: `test_mei_to_humdrum_engine.cpp`, ten cases of the
first build and "the text of an ending's bracket stands right above its
label where the staff is in two voices", "a measure that holds nothing
is left out, and the barlines around it stand", "a section whose
measures hold nothing gets no label, and the export of the read-back
export has its labels".

### 20. Chord symbols

`Tool_mei2hum::parseHarm` read a chord symbol's text and returned: the
code that places it was commented out, and no export held one (117051
`<harm>` elements in 2565 of the 2785 scores of the corpus).

Each `<harm>` is now a token of a spine of free text beside its staff:

- **`**cdata`, not `**mxhm`.** The converter's grid names the spine
  `**mxhm`, which is MusicXML's root and kind: a reader of that takes
  "G-" for G flat, drops the "/" of "C/E", and garbles every "♭". The
  spine is renamed after the grid is written out, and a second line says
  `*above` in it (a reader puts `**cdata` below the staff unless told).
- **Where.** On the line of the notes that start at its beat. Where none
  does, on a line of its own after the last note that started before it,
  with nothing in the staves: a reader spaces such lines evenly between
  the notes around them, so the place is exact for a symbol half way and
  near it otherwise. At the end of its measure or after it, on the last
  note. The beat is counted in the meter of the staff the symbol is for.
- **Two at one place** are one token, one after the other with a space
  between: a reader gives them back as one symbol with both texts.
  **The same text a second time at one place is not written again.** A
  file can draw one symbol twice, one on top of the other (633 places in
  86 scores of the corpus hold the same text two or more times and
  nothing else, and 40 more hold a text twice among others); joined to
  itself it came back as "A A".
- **A rest of several measures** is written out as that many measures
  (patch 10). Its chord symbols are written with the first of them only:
  under every one, a reader could not make one rest of them again.
- **Left out, with a warning:** a symbol for a staff the score does not
  have; one with no `@tstamp`, or before the first beat, or in a measure
  with nothing in it; one on a staff past the hundredth (the grid keeps
  count of chord spines for a hundred staves, and the symbol would stand
  in a column the file does not have). Left out in silence: a text that
  is empty, ".", or starts with "!", "*" or "=", which a reader would
  take for no token, a comment, an interpretation or a barline.
- A tab, a line break or a carriage return in the text is a space.

`parseHarm` writes into the last measure of the grid. That is always the
measure `parseMeasure` has just made: `parseMeasure` adds its measure to
the grid before it does anything else and takes none away, and
`parseHarm` is called right after it has returned (from `parseSection`,
`parseLem` and `parseRdg`), with nothing between. The only other place
that adds a measure is `parseStaffDef`, which is reached from a
`<scoreDef>` outside a measure. (The measures that hold nothing are
taken out of the grid when the whole score has been read, not before.)

`HumGrid::setHarmonyCount` tested its index with `>` where `>=` is
meant: for the hundred-and-first staff it wrote one past the end of its
vector (seen with AddressSanitizer). Nothing called it for the converter
before; `Tool_musicxml2hum` does, for a score of more than a hundred
parts.

**Declared limit, not mended.** The chord symbols of a re-opened export
do not follow a transposition. The notes of a Humdrum file move with the
transposition the reader is asked for; its chord symbols are free text,
which the reader wraps in a `<rend>`, and the engine's transposer looks
for a chord's root one level down only. A score opened from MusicXML and
transposed a tone up shows D, Bm7, A/C♯; its export, opened and
transposed, shows C, Am7, G/B over the same notes. A case holds this as
it is ("the chord symbols of a re-opened export stay as they are written
when the score is transposed"). On tb.11 an export has no chord symbols,
so nothing wrong is shown there.

**What comes back, counted for each `<harm>` element** (the 2619 scores
of the corpus that play the same, 2515 of them with chord symbols):
114148 go out. 109480 come back as themselves, with their text on their
staff, measure and beat. 3338 stand with another text at their place
(1581 places) and come back as one symbol with the texts joined. 694
are a text that is already written at their place, and are written
once (at 587 places every text is the same). 610 come back in their
measure on another beat, and 26 are lost (in 12 scores); 12 symbols are
read back at a place the original has none at. In all, 111683 `<harm>`
elements are read back. On the patches as first built, of 114081: 108826
as themselves, 3252 joined, 1359 doubled into a symbol with one text in
it twice (623 places), 606 on another beat, 38 lost. (The first entry said "110990
of 111629 come back": that counted places after joining the texts of a
place on both sides, which hid the joined and the doubled ones.)

Still not carried: the exact beat of a symbol between two notes unless
it is half way; two different symbols at one place as two elements (they
come back as one, with a space); a symbol before the first beat or with
no `@tstamp`; figured bass and the other kinds of `<harm>` are written
as their text; a symbol after the first beat of a rest of several
measures (it is written on a line of its own in the first of them, which
then comes back as a measure of rest of its own, and the others as one
rest). In a measure the converter has no length for (a staff whose only
notes are in a layer after one that holds nothing), a symbol between two
notes is written on the note before it.

Regression test: `test_mei_to_humdrum_engine.cpp`, eleven cases of the
first build and "the same chord symbol twice at one place is written
once", "chord symbols a little after a note have lines of their own, in
the order of their beats", "a beat is counted in the meter of the staff
it is said for".

### 21. The reader: rests of several measures, labels and chord symbols

`HumdrumInput::analyzeMultiRest` makes one `<multiRest>` of consecutive
measures that hold nothing but a whole-measure rest of the same length,
parted by plain barlines. A measure whose rest stands under a `**mxhm`,
`**dynam` or `**text` token, or under words, is not folded into the rest
before it. Two things were not looked at:

- **A `**cdata` token.** Of several measures of rest with a chord symbol
  each, all but the first were folded into one rest and their chord
  symbols dropped (five measures under G, C and D came back as one rest
  under G).
- **A section label.** Two whole-measure rests with a label between them
  (the last measure of one section and the first of the next) were made
  one rest: the second section went with its first measure, an expansion
  list that names it then names what is not there, and nothing of the
  list is followed.

Both are what patches 19 and 20 write. The patch adds one question,
asked in the two places where a rest is folded into the rest before it:
does this rest keep its measure? It does when a label stands between it
and the rest before (before or after the barline that parts them), and
when a non-null token of a spine whose type starts with `**cdata` stands
on its line. Nothing else of the function is changed, so **the patch
only ever takes folds away**: it makes no rest of several measures that
tb.11 did not make. A rest under a chord symbol still takes the plain
rests after it into a rest of its own, by the rule for plain rests (the
same length, a plain barline between).

**What this changes for a file that loads today.** A Humdrum file is
built differently by a seeded load when, and only when, tb.11's reader
made one rest of several measures out of a run of whole-measure rests
that has

1. a non-null token of a spine whose type starts with `**cdata` on the
   line of a rest of the run that is not its first, or
2. a line whose first field is a section label (`*>` followed by a name,
   with no `[` in it: not an expansion list) between two rests of the
   run. A label that stands in another spine only does not count: such
   a run is one rest, as it was (a case holds that).

Such a run is cut before each such rest. The file then has more
`<measure>` elements (one more for each cut); every measure after the
first cut has another ordinal; the ids the reader makes from line and
field numbers stay, and the seeded ids of what is built after the cut
(rests of several measures, the text of chord symbols) move; the chord
symbols and the section or ending that were dropped are built; and
where a section was dropped the order of play is another. Two examples,
each as tb.11 built it and as it is built now:

- one staff, `c | r | r under G | r | d`: one rest of three measures
  and no chord symbol; a measure of rest, then a rest of two measures
  under G;
- two staves, list `[A,A,B]`, a label between two measures of rest:
  played C r r, C r r, D; played C r, C r, r D.

A mark anchored by measure ordinal on such an imported file would move.

No file MuseNote wrote before tb.12 is of either kind (its exports held
neither a label nor a `**cdata` spine: all 2785 exports of tb.11 give
the same MEI on both readers), none of the 189 Humdrum files of the
parity gate is, and MuseNote has no Humdrum file among its assets and
test fixtures. As patch 15 does for the ABC files it is about, this
patch changes what an importer builds for an input that loads today.

A plain run of rests is one rest as before, also with a blank line, a
change of clef or an expansion list between two of them.

**Patch 19 is not to be shipped without this one** (the numbers are in
its section); and without it the chord symbols of patch 20 that stand on
runs of rest measures are lost on the way back (487 `<harm>` elements
fewer are read back, in 144 scores of the corpus).

Known, and left as it is: a rest under a `**mxhm`, `**dynam` or `**text`
token, or under words, takes the plain rests after it across any
barline, a repeat sign or a double barline too, and the sign then stands
after the whole rest: `c | r under p :| r | d` is played with the repeat
ending a measure late. That is upstream's and on tb.9; the patch leaves
those files as they load today, and does not give the fault to a rest
under a `**cdata` token (a case holds that).

Regression test: `test_mei_to_humdrum_engine.cpp`, five cases of the
first build and "a Humdrum file with a label before the barline between
two measures of rest keeps both, and one with a label in another spine
than the first does not".

### 22. A double barline, dynamics and hairpins, words where no note starts, signs and marks, and what a file says wrongly

What the export left out or misplaced, and what it did with a staff or a
beat that a file gives wrongly, each a few lines of `Tool_mei2hum`.

**What was left out or misplaced.**

- **`right="dbl"`** was not read: a double barline came out as a plain
  one (850 exports of the corpus hold one now, 1778 in all).
- **A dynamic** went to the first note of its measure, whatever its
  beat: the test for "past it" was true of every note up to it. It is on
  the note that starts at its beat. Where none does, it is moved to the
  next note, or to the last of its measure. Two dynamics are not joined
  in one token: a reader takes the letters of "f ff" for one dynamic,
  "fff". So one of two at one note is left out, and that is said: a
  dynamic that is moved to a note that has one already is left out ("a
  dynamic with no note of its own is left out"), and a dynamic at its
  own beat takes the place of whatever its note holds, one that was
  moved there or another at the same beat ("a dynamic takes the place of
  another at its note"). (The first entry said the one on its own beat
  is kept "with a warning" whichever is written first; when the moved
  one was written first it went without a word.)
- **A hairpin and the dynamic on its line.** The signs of a hairpin are
  written when every measure has been read, each on the note of its
  beat, and they took the place of what stood there. With dynamics on
  their own beat, "p, a crescendo from that note, f where it ends" came
  out with neither dynamic, and a crescendo that ends where a diminuendo
  starts lost one of the two. That is the shape MuseNote's own editor
  writes (`<dynam>` and `<hairpin>` with `@tstamp`). A sign now joins
  what its line holds: `p <` at the start, `[ f` at the end, `[ f >`
  where one hairpin ends, a dynamic stands and the next hairpin starts.
  Verovio's reader takes the letters of such a token for the dynamic
  and the rest for hairpins, and takes an opening sign with a closing
  one straight after it (`< [`) for a hairpin as long as its note; so
  the sign that closes a hairpin stands first and the sign that opens
  one last, unless it closes the hairpin that opens on that very line.
  No dynamic is lost to a hairpin and no hairpin to a dynamic.
- **The words of a `<dir>`** at a time no note starts were left out
  ("dir elements not occuring at note/rest times are not yet
  supported"): every "D.C. al Fine", "To Coda" and "Fine", which stand
  at the end of their measure. They are written on the last note or rest
  of the staff's first voice before them. Never on a line where that
  voice has nothing (the line of another staff's note, or of its grace
  note): Verovio's reader puts a space into the voice for words on no
  token, and what follows is played late. (Words at the very time a note
  of another voice starts are on that line, as before.) The beat is
  counted in the meter of the staff the words are for.
- **`<repeatMark>`** was not known. `func="segno"` and `func="coda"` are
  written as the words of a direction, `[segno]` and `[coda]`, which
  Verovio's reader draws as the signs (514 signs in 287 exports of the
  corpus); it gives them back as `<dir><symbol glyph.name>`, which is
  written the same way again. A repeat mark with words is written as its
  words. One with neither keeps a warning. No other `<symbol>` is
  written: the reader's names for them are not the engine's.
- **A mark given by the note it starts on.** MuseNote's own editor
  writes a navigation mark as `<repeatMark func=".." startid="#note"
  place="above">`, with no `@tstamp` and no `@staff`; the converter read
  only a beat and left every such mark out ("no timestamp on dir
  element"). A `<repeatMark>` or a `<dir>` with no beat (none, or one
  that is no number) is now written on the line and the staff of the
  note, rest, chord or whole-measure rest its `@startid` names: the id
  of what a token was made of is kept with the token. So a segno, a
  coda, a "Fine" and a "D.C. al Fine" made in MuseNote are exported and
  come back on their beat, the signs as signs and the others as their
  words. (Not one on the first note of a measure in which its staff goes
  from one voice to two, nor in a first measure of two voices: it is
  written before the voices part, where a reader does not find it, as
  words with a beat are. Found by the second review.) A mark that names nothing of its own measure (no id, a note of
  another measure, a note inside a chord, a grace note at the very start
  of a measure) is left out with a warning that says its measure. A
  `<dynam>` with `@startid` and no beat is left out as before (its own
  function, not this path); the editor writes dynamics and hairpins
  with `@tstamp`.

**What a file says wrongly.** The staff of a `<dir>`, a `<repeatMark>`,
a `<dynam>`, a `<hairpin>` and a `<staff>` is a number the file gives,
and the converter looks up by it what it keeps for each staff.

- **A staff the score does not have.** The meter of the staff was read
  with the number unchecked in `parseDir` and `parseDynam`: past the end
  of where the meters are kept for a number above a thousand or below
  one (a heap-buffer-overflow under AddressSanitizer, on tb.11 too;
  `<repeatMark>` was a new way to it with the first build of this
  patch), and with the first build the whole export was given up for a
  `<dynam>` with a negative staff. A
  hairpin's staff was read with `stoi()`, which throws on text that is
  no number, and looked up unchecked when its signs were written. A
  `<staff>` with such a number had each of its notes refused where they
  were to be written, but a whole-measure rest or a syllable on it was
  looked up first, and the whole export was given up. Each of these is
  now refused before anything is looked up, with a warning that says the
  element and its measure and nothing of the file's own text ("dynam for
  a staff the score does not have in measure 7"), and the rest is
  written: in `parseDir`, `parseDynam`, `parseHairpin`, and for a
  `<staff>` in `parseMeasure` and `parseSection`. (`parseHarm` refused
  such a staff from the start.) A staff with no number of its own is the
  one after the staff read last, as before.
- **More staves than are kept count of.** What is kept for a staff (its
  meter, the length of its measure, its count of verses) is kept for a
  thousand staves, and the number of staves was taken from the first
  measure, however many it has. A score of more is written as far as a
  thousand, with a warning.
- **A beat that is no number.** `@tstamp` and `@tstamp2` were read with
  `stof()` and `stod()`, which throw on text that starts with no number
  ("x", "soon") or with one that is none to count with ("nan",
  "1e999"), and nothing in the converter catches: one such attribute and
  there was no export. Such a beat is no beat: the element is left out
  as one with no `@tstamp` is (or, for a mark, written by its
  `@startid`), and the rest is written. A number with something after it
  ("3rd") is read as it always was, up to where the number ends.
- **Words, or a tempo mark, that stand in their measure before the
  staff they are for.** The line made for them had as many staves as had
  been read so far, not as the score has: the words had no place in it,
  and the line had too few fields, so that the file was refused when it
  was read back. (The tempo mark's line was found by the second review.)
- **The text of a dynamic** was written as it stood: a tab or a line
  break in it made a line of a field too many, or two lines, and a text
  that begins as an interpretation, a comment or a barline does was
  taken for one. The file was refused when it was read back; with the
  first build a hairpin on the same note took the text's place, and the
  file was read by that accident alone. The text is one token, as a
  chord symbol's is, and one that a reader takes for no token is left
  out. (Found by the second review.)
- **A measure that holds nothing but a change of clef.** The grid moves
  a clef that a measure starts with to the end of the measure before it,
  and left such a measure with no line at all, which it cannot write:
  the measure before lost its barline (a repeat sign with it), and when
  it was the last measure of a score the grid looked for the last line
  in a list with nothing in it (the process ends there under the
  standard library's own checks). `HumGrid::adjustClefChanges` now
  leaves a clef that is the only line of its measure where it is.
- **A syllable on a note of a chord** (`<note syl="la">` inside
  `<chord>`), or on a grace note at the very start of a measure: such a
  note has no line of its own, the syllable was written into the line
  that is not there, and the process ended. It is left out, as a
  `<verse>` of such a note is.

**What is said.** The warnings these patches add say what is left out,
with its measure where it stands in one, and nothing of the file's own
text. Older warnings of the converter do say text of the file, as on
tb.11: the words of a `<dir>` or a `<repeatMark>` that has a beat and
names no staff ("staff number required on dir element in measure 3
(ignoring text: ...)"), the text of a `<dynam>` given by `@startid`, an
octave that is no number, the name of an element the converter does not
know. What the converter says
reaches the log as text since the integrator's patch of the log calls
(both places in `toolkit.cpp`), so a percent sign in such words is no
longer the format of a message. (The first entry said that all the
warnings of this patch are free of the file's text; that was true of
the warnings added, not of the one for words with no staff, which the
patch gave a second element to reach.)

Still not carried: `<repeatMark>` as an element (it comes back as a
`<dir>` with the sign or the words) and the `@type` of jump words; the
sign in MuseNote's "To Coda", which its editor writes as a letter of the
music font inside the words (U+E048 in `<rend fontfam="smufl">`): it is
written as that letter, which a reader draws in the font of the words (a
case holds that); words with a sign in them at the second export (the
reader nests the sign in a `<rend>` the converter does not look into:
"To [coda]" is written once and not again from the read-back); a double
barline before a repeat start; a final barline before a repeat start; a
tempo mark that is not on the first beat; words on the first note of a
measure in which a staff splits into two voices (they are written before
the split, where the reader does not find them: as on tb.11); a hairpin
with a dynamic between its two ends (the reader then shows the word
"cresc." in the hairpin's place).

Known, and left: **a staff that transposes by more than an octave** is
exported by whole octaves only (`Convert::transToBase40` knows no
interval past an octave); mending it changes how every file exported so
far reads back, which needs the owner's word. **A negative meter unit**
(`meter.unit="-4"`) is exported as `*M4/-4`, and the read-back does not
come back (`smf::MidiMessage::makeTimeSignature`; on tb.11 too). **An
MEI whose later measure has a staff with no `<staffDef>`** ends the
process when the engine loads it (`setscoredeffunctor.cpp`, on tb.11
too); the converter leaves such a staff out. **A `<staff>`, a
`<staffDef>` or a meter unit whose number is no number** gives the whole
export up (`stoi`); the engine does not load such a file either. **A
chord symbol's text of any length** is written, and the reader is slow
on a very long one (200,000 letters: a minute). Three hairpins that open
on one note come back as one, and word dynamics ("cresc.", "poco f") are
written and not read back as dynamics, on tb.11 too.

Regression test: `test_mei_to_humdrum_engine.cpp`, four cases of the
first build and "a mark, a dynamic or a hairpin for a staff the score
does not have is left out, and the rest is written", "a beat that is no
number is no beat: its mark, dynamic or hairpin is left out, and the
rest is written", "a staff the score does not have is left out with what
stands on it, and the rest is written", "a score of more staves than the
converter keeps count for is written as far as it does", "a hairpin
stands with the dynamic on its line, and with the hairpin that ends or
starts there", "a navigation mark made in MuseNote is written on the
note it starts on", "a measure that holds a change of clef and nothing
to play keeps its clef, and the barlines around it stand", "a syllable
written on a note of a chord is left out, and the engine goes on",
"words that stand in their measure before the staff they are for are
written in a line as wide as the others", "a dynamic that takes the
place of another is said to", "words where no note starts are not put on
the line of another staff's grace note", "a sign with words before it is
written with them, upright as a sign alone is"; and, after the second
review, "a dynamic's text is one token: a tab or a line break in it is a
space, and what a reader takes for no token is left out", "a tempo mark
that stands in its measure before one of the staves is written in a
line as wide as the others", "a hairpin in a measure that holds nothing
is left out with its measure, and the engine goes on", "a hairpin that
ends in a later measure stands before the dynamic on its line, and two
that start on one note are both written", "a chord symbol whose text is
part of another's at its place is a symbol of its own".

### tb.12: patches 19 to 23

By the owner's decision of 2026-10-12 ("Build it all"): the whole of
what the investigation of the export proposed, as separate patches with
their own tests, under an exception to this branch's rules on size and
on features, and with one declared limit, which is pinned by a case and
not mended: the chord symbols of a re-opened export do not follow a
transposition (patch 20). The four patches were built, then reviewed by
an engineer who had not written them, and made again with what the
review found mended: this is the second build, and every number below
is measured on it. A second engineer then reviewed the second build and
found it safe to ship; what that review found is at the end of this
section. Patch 23 is another matter and has its own section.

Measured apart, as for tb.9 and tb.10: the parity gate sees neither the
export nor the order a Humdrum file is played in. tb.11 against tb.11
with the four patches and the integrator's patch of the log calls, the
same toolchain, one process per score, over the 2785 scores of the
corpus. "As first built" is the same with the four patches before
their review.

**The round trip.** Each score exported, the export read back with
default options, and what it plays compared with what the original
plays:

| | the same | another number of notes | differ otherwise | refused | end the process |
| --- | --- | --- | --- | --- | --- |
| tb.11 | 1700 | 924 | 160 | 1 | 0 |
| patches 19 to 22 as first built | 2618 | 2 | 164 | 1 | 0 |
| patches 19 to 22 | 2619 | 2 | 164 | 0 | 0 |
| patches 19, 20 and 22 without patch 21 (tb.11's reader) | 2613 | 2 | 170 | 0 | 0 |

No score that matches on tb.11 stops matching, and none that matches
on the first build. 919 match that did not on tb.11: 900 of the 924
that played another number of notes (22 of them now differ otherwise, 2
are as they were), 18 of the 160 that differed otherwise (142 still
do), and the one that was refused, All_Through_the_Night (patch 19, "a
measure with nothing in it"). The two with another number of notes are
Le_mille_bolle_blu and the MEI fixture BrookeWestSample. Without patch
21, Early_Mornin_Rain matches on tb.11 and no longer does, six scores
match only with it, and 9 scores lose an ending.

**Read back the way the apps read a file** (drawn, then loaded again
with `expandAlways` for the timemap and the MIDI): the same verdict for
every score, 2619 / 2 / 164.

**Second generation** (the read-back exported again, and that read
back): 2610 play what the original plays, 5 another number of notes,
170 differ otherwise; none ends the process, at either generation. Ten
play the same at the first generation and not at the second
(Caresse_sur_l'océan, Electric_Feel, Heartbeats, Here_Comes_the_Sun,
Home, Les_Feuilles_Mortes, Oh,_Pretty_Woman, Song_For_Ireland,
The_Logical_Song, Woman_In_Love), the same ten as on the first build.
Ten second exports hold "ZZZ" tokens, five first exports do (as on
tb.11).

**Endings.** All 2364 endings of the 1063 scores that have one come
back as endings; what the brackets say is the same in 1055 of the 1063
(1054 on the first build: Olsen-Banden is right now). In the other 8 a
bracket says nothing, and the reader shows the ending's count. 400
bracket texts are written, in 336 exports, each right above its label.

**Chord symbols**, counted for each `<harm>` element in the 2619 scores
that play the same (2515 of them have chord symbols): 114148 go out;
109480 come back as themselves; 3338 come back joined to another text
at their place (1581 places); 694 are a text already written at their
place, written once (587 places hold nothing but one text several
times); 610 come back on another beat of their measure; 26 are lost, in
12 scores (a symbol before the first beat, which is left out; one in a
measure the converter finds nothing in; symbols at the end of a short
measure, which are joined to the one before; and those after a measure
the converter writes nothing for, which are counted a measure off); 12
are read back at a place the original has none at. With tb.11's reader
in the place of patch 21, 487 fewer `<harm>` elements are read back, in
144 scores.

**The text of every export against tb.11's**, column by column, through
every split and merge of the spines: the same notes in the same order in
all 2785, and the same syllables. What differs:

- every export has a list and its labels (8382 labels: 6018 of sections
  and 2364 of endings, the endings in 1063 exports), and 2565 have a
  chord spine (114473 tokens);
- 850 exports hold double barlines (1778);
- three exports have one barline more: Fatback and Green_Onions (the
  end of a repeat before a section whose first measure the converter
  finds nothing to play in) and All_Through_the_Night (its last, where
  tb.11 writes a broken line);
- in 8 exports a barline has another number of fields in its staves (26
  barlines), because the voices of a staff are joined before a label
  and parted after it (patch 19);
- 17 exports gain dynamics or hairpin signs, 38 dynamics and 19 signs
  (356 where tb.11 writes 299); none loses one;
- 1095 exports hold the words of directions and signs (4135 tokens)
  where 911 did (2984), and 287 of them hold segno and coda signs (514).
  In 6 exports words stand right before a tempo mark of the same beat,
  where a reader does not find them (as on tb.11), and in 4 a sign
  stands among words.

**Against the first build of these patches**, the same way: 2656 of the
2785 exports are the same file, byte for byte. Of the other 129: in 113
a chord token no longer holds one text twice (the tokens are as many);
15 gain dynamics or hairpin signs that the sign of a hairpin had taken
the place of (15 dynamics and 19 signs; none loses one); Olsen-Banden has the
text of its bracket above its label; All_Through_the_Night has its last
barline and a well-formed last line. The notes and the syllables are
the same in all 2785.

**What the reader patch changes for files that load today**, each file
loaded with `{"xmlIdSeed":1}` on tb.11 and with the patches, the MEI
compared byte for byte but for the time it was written:

- the 189 Humdrum files of the parity gate: the same for all 189 (4 are
  refused, on both);
- the 2785 exports of tb.11, which are the Humdrum files MuseNote wrote
  up to now: the same for all 2785 (1 refused, on both);
- MuseNote has no `.krn` file among its assets and its test fixtures;
  the two Humdrum files its device test holds as text have labels and no
  measure of rest.

Of the 2785 exports of the patched converter, 146 are built differently
by the two readers (more measures with patch 21, never fewer): that is
what patch 21 is for. The reader is the first build's, unchanged by the
second.

**Memory.** A Debug build of the final sources with AddressSanitizer
and the standard library's own checks switched on
(`_LIBCPP_HARDENING_MODE_DEBUG`): the 141 native cases, together and each
in a process of its own, with no report. And hostile inputs, one process
each, every one taken each way an app takes a file: the raw MEI
converted; the MEI loaded, taken back from the engine and converted;
each export read back with default options and the apps' way, drawn and
played, exported again, and that read back (about 2000 conversions and
4000 read-backs in all).

- The review's 321 hand-made and random inputs: 315 end with 0 and no
  report (one of them, a measure of several thousand long notes, only
  when run alone: beside the other runs it did not come back in ten
  minutes). The other 6 end the process when the engine itself loads the
  hostile MEI, after the converter and the reader have taken the raw
  file and its export without a report: an assertion of the Debug build
  in `setscoredeffunctor.cpp` (a staff with no `<staffDef>` in a later
  measure, 1 input) and in `preparedatafunctor.cpp` (an `<ending>` or a
  `<section>` that holds nothing, 5 inputs). Neither is in the converter
  or the Humdrum reader, and both are on tb.11.
- The review's two slow inputs (a negative meter unit; a list of 120000
  references) do not come back in two minutes: the two "known" of
  patches 19 and 22.
- The first build's 112 hand-made inputs and 182 scores of the corpus:
  all end with 0, no report.
- 67 inputs made for this build (a staff, a beat and a number of staves
  that a file says wrongly; measures with nothing in them or with a clef
  alone; scores of 102 and of 1100 staves): 61 end with 0 and no
  report; 4 end the process when the engine loads them, by the same
  assertion about a staff with no `<staffDef>`; and the two scores of
  1100 staves come back only when run alone.

The three inputs of the review that ended the process on the first
build and not on tb.10 (a `<repeatMark>` with percent signs in its
words, twice, and one for staff 5000) end with 0 and no report.

**Native tests** (`verovio_engine_tests`, 141 cases; 90 on tb.11): all
pass, together and each in a process of its own, on the Release build
and on the sanitizer build. On a fresh copy of tb.11 the four patches
apply in order with no offset, each stage builds and passes tb.11's own
90 cases, and after the fourth 139 of the 141 pass: the two that do not
are the integrator's cases about the log text, which need its patch of
the log calls. Of the 51 new cases, 49 fail or end the process on
tb.11's engine (46 fail, 3 end the process: the two about the log and
the syllable on a note of a chord). The two that pass there hold what
must not change: a score in which the converter finds no staff is
written with no label and the engine goes on, and a rest under a chord
symbol is not made one with the rest after a repeat sign or a double
barline. With the patches as first built, 14 of the 19 cases of the
second build fail or end the process (13 fail, the syllable on a note of
a chord ends it), and the 5 that pass hold what the first build did
right and no case held (the review's surviving breaks).

**Deliberate breaks.** 209 breaks of the lines and conditions of the
four patches, each compiled into a second copy of the tree behind a
number and switched on one at a time, in a build with AddressSanitizer
and the standard library's own checks, against the cases of the Humdrum
file: the 77 of this build, the review's 19, and 113 of the first
build's 115 (the text two of them stand on is gone; a break of this
build stands for each). 207 are caught, 192 by a failing case and 15
by ending the process. All 19 of the review's are caught, the seven no
case caught before among them: the two about a chord symbol a little
after a note and the one about the first staff's meter, the one about
words on a grace note's line, the one about a sign with words, and the
two about a label before the barline of the second rest and in a spine
that is not the first. Two breaks are caught by no case, and each is
the same program as the sources:

- "the place of a mark that starts on a note is worked out from its
  beat too": that place is read only for a mark with no note to start
  on, so working it out for the others changes nothing.
- (of the first build) "labels are written where there is no staff":
  with patch 22 a score in which the converter finds no staff has every
  staff refused, so it holds no note, no child gets a label, and the
  test that was broken never decides. It stays for patch 19 on its own,
  where a case needs it.

**The second review**, by an engineer who had written neither build:
safe to ship. Its 302 hostile inputs of its own, each taken every way an
application takes a file, on the sanitizer build with the standard
library's checks: none ends the process in the converter or in reading
an export, and no report; 28 trip the engine's own assertion when it
loads the hostile MEI (a staff with no `<staffDef>`), as on tb.11, one
another of its assertions (a hairpin whose end is before its start),
and one is the long chord text above. Every input the first review
named is mended. On every eighth score of the corpus (349) none that
matches stops matching and no dynamic is lost. It found the two faults
that section 22 marks as its own (a dynamic's text, a tempo mark's
line), both mended, and nine deliberate breaks that no case noticed:
five cases were added, which catch the four that matter (a hairpin in a
measure that holds nothing, which is memory given back and written to;
the sign that closes a hairpin in a later measure; a second hairpin on
one line; a chord text that is part of another), and the others are
recorded here: a mark with a beat, a staff and a note it starts on goes
by its beat; a mark that starts on a note stands after a grace note
before it; a layout line before a clef; two measures in a row that hold
nothing; a label that is not the very next line.

After it, on the final sources: 146 native cases (90 on tb.11), all
passing together and each in a process of its own, and on the sanitizer
build. Nine more deliberate breaks, of the two fixes and of four of the
review's: eight caught; the ninth (the tempo set in the staves read so
far only) is the same program, as the grid copies a tempo mark to every
staff of its line. The round trip, read back the way the applications
read a file: 2619 the same, 2 another number of notes, 159 differ
otherwise, 5 with no verdict (as on tb.11), none refused; no score that
matches on tb.11 stops matching, and the two fixes change the export of
no corpus score. Parity gate, tb.11 against tb.12: 19930 outputs, 0
differ; seeded ids on a fresh thread the same for 2785 of 2785.

Known, not changed (beyond what each section says): the 164 scores whose
export does not play what the original plays for other reasons and the
two that play another number of notes; the ten scores of the second
generation above; a chord symbol after the first beat of a rest of
several measures (the first of its measures comes back as a measure of
rest of its own under it, the others as one rest); under a
transposition, the chord symbols of a re-opened export (the declared
limit); the reader's time for a long expansion list, a staff that
transposes by more than an octave, a negative meter unit and a staff
with no `<staffDef>` in a later measure (patches 19 and 22, "known").

**Found on the way, not in these patches** (each with a file that shows
it, in the work's scratch directory; all of them on tb.11 too):

- `Tool_mei2hum::processHairpin` counts the beat of a hairpin wrongly
  in a meter whose unit is not a quarter note (it multiplies a time in
  quarter notes by four and divides by the unit, where the beat is that
  time by the unit over four), and with the meter of the thousandth
  staff, which only a meter in the `<scoreDef>` sets: in 6/8 a hairpin from beat 1 to
  beat 4 is written from the first eighth note to the sixth, in 2/2 one
  from beat 1 to beat 2 ends on the second quarter note. In 4/4 it is
  right. Mending it moves the hairpins of every export in such a meter.
- Words and a tempo mark at one beat, the words written first: the
  layout line stands before `*MM`, and a reader does not find the words
  (6 exports of the corpus).
- Words with a sign in them ("To" and a coda sign) come back from the
  reader with the sign inside a `<rend>`, which the converter does not
  look into: the second export has neither the words nor the sign (4
  such tokens in the corpus).
- A tempo mark that stands in its measure before one of the staves is
  written in a line as wide as the staves read so far: with two staves,
  a line of one field, and the file is refused when read back.
  (`parseTempo` sizes its line by `m_maxStaffInFile`, as `parseDir`
  did.)
- The grid counts verses for a hundred staves: a score whose
  hundred-and-first staff is sung gives no export
  (`HumGrid::setVerseCount` lets the index one past the end through),
  and one whose hundred-and-second is sung gets a line with one field
  too many.
- `analyzeMultiRest`: a rest under a `**mxhm`, `**dynam` or `**text`
  token, or under words, takes the plain rests after it across a repeat
  sign or a double barline (patch 21's "known").
- `Tool_mei2hum::parseStaff` takes a staff's length from its first
  layer: a staff whose first layer holds nothing and whose notes are in
  a later one makes a measure of no length, the next measure is written
  into it, and its barline is lost.
- In the Dart wrapper, `stripHumdrumSecondaryExpansions` left a
  secondary list as it was when it stood in the first spine with null
  interpretations beside it (`*>norep[A,B]<TAB>*`): every column had to
  match. The engine then followed no list, and the file was played
  without its repeat. Mended in the wrapper (MuseNote's side) with the
  vendoring of this tag.
- Loading an MEI with an `<ending>` or a `<section>` that holds nothing
  trips an assertion of a Debug build (`preparedatafunctor.cpp`, line
  1587); found by the review, in five of its random inputs.

### 23. What the engine says of a file is text, not the format of a message

`LogWarning`, `LogError`, `LogInfo` and `LogDebug` take a format, as
`printf` does. Forty-one calls handed them, as that format, text that
holds words of the file:

- `Toolkit::LogRedirectStop` and `LogRedirectStart` (`toolkit.cpp`), with
  everything a converter wrote to `cerr` while it worked. The MEI to
  Humdrum converter says what it leaves out with the words themselves
  ("staff number required on dir element ... (ignoring text: ...)"). A
  score whose words hold a percent sign ended the process when it was
  exported: "%s" eight times read memory that is no text, "%n" wrote to
  it.
- 33 warnings of the Humdrum reader (`iohumdrum.cpp`), several of which
  name a line or a token of the file ("Decoration is invalid: ...",
  "Problem parsing mensuration: ...", "dirtok for ... is empty"). A
  Humdrum file with a percent sign in such a line ended the process when
  it was opened; and a rhythm written with a percent sign (`4%3`), which
  is ordinary kern, was read as a format wherever a warning named its
  token.
- 5 messages of the PAE reader (`iopae.cpp`) and one debug line
  (`convertfunctor.cpp`).

The applications run the engine with its log switched on and at the level
of warnings, so each of these was reached.

**What the patch does.** Each of the forty-one calls passes its text as
the argument of `"%s"`. And the four functions are marked as printf-like
(`VRV_LOG_FORMAT` in `vrv.h`, an attribute for GCC and Clang, nothing
elsewhere), which is what lets a compiler see such a call at all: with
the mark, `-Wformat-security` names every call whose format is not a
literal. The applications build the vendored engine with every warning
off, so no build of theirs says anything; the package has an audit for
it (`tool/log_format_audit.py`, MuseNote's side, run at each vendoring):
it compiles every engine source again, syntax only, with that one check
as an error, and it refuses to run when the mark is not there. It found
the forty-first call.

No output of any score changes: a message that held no percent sign is
the same text. No object is built or removed.

Carried because the calls are the engine's.

Regression test: `test_mei_to_humdrum_engine.cpp`, two cases (words
with percent signs in a score that is exported; a Humdrum header line
with percent signs in a file that is opened). On tb.11 both end the
process. Six deliberate breaks, each caught: the two calls the cases
reach by the cases, two of the other calls by the audit, and the mark
taken away or emptied by the audit, which then says it cannot see.

Known and left: the same check with `-Wformat` names 12 calls whose
arguments are of another type than their format says (a `size_t` for
`%d` in `doc.cpp`, `iomusxml.cpp`, `preparedatafunctor.cpp`,
`resources.cpp` and `editortoolkit_shared.cpp`; one argument too many in
`ioabc.cpp`; and in `editortoolkit_neume.cpp`, which the applications
do not use, a number given for `%s`). Upstream's, not changed here.

### tb.13: patches 24 to 29, and the amendment of patch 19

From the two reviews of tb.10 and their second readers, the attack on
tb.11, and a reading of the whole ABC reader. tb.10 and tb.11 added none
of these faults: each is the same on tb.9. The stage for every
comparison below is tb.11: the five patches were built and measured on
it before tb.12 was tagged, and "with the patches" is tb.11 with them.
tb.13 is tb.12 with them, with what the review of tb.13 found mended
(patch 29 among it) and with the amendment of patch 19; its gates were
run again on it. Both are at the end of this section.

**24. ABC: no input ends the process.** `ABCInput` read on for the
character that closes a thing without asking where its line ends, kept
objects it had deleted, and took a number of the file as it came.
Thrown out of the library, and so the end of the process:

- an inline field with no `]` on its line (`[K:D …`), and `[|:`, a bar
  line, which was read as a field named `|` up to the next `]`;
- a `!` that ends a line (the line-break sign of ABC before 2.1, in old
  tune books), and a `!` that no other closes;
- a `"` with nothing after it, and a text that is not closed;
- a tuplet that is the last thing on its line (its place came back as
  -2, and the line was read from before its start);
- lyrics under a line of music that ends in grace notes (the note was
  read before its index was looked at);
- a key of more than seven flats (`K:Fb`, `K:Db min`: the steps to
  alter were read from before the first of the seven);
- a tempo with no number after its `=` (`Q:1/4=fast`), or one too large
  (`std::stof`), and a tempo text with no closing quote (cut at "no
  position").

An object that was not there, or was gone:

- a `]` with no chord open;
- a file with an `X` and no key after it: the tune was never begun, and
  the end of the reader read it. A key that is the file's last line,
  with no line end, was not read at all (a line was read only while
  another followed it), and a key with nothing in it (`K:`) was no
  field: the lines of music after it were taken for the header, to the
  end of the file or into the next tune;
- an `X` with no number (`X:`, `X: `, `X`) began no tune: the header's
  end read the tune that was not there, or, for a second tune, put its
  score into the tune before, whose export the engine could not read
  back;
- line breaks set to `<none>` in the header and set back after it: the
  first line of music ended in a section with nothing in it, whose last
  child was asked what it is;
- a chord symbol, a slur or a tie open in a last measure that has no bar
  line, at the empty line that ends the tune: deleted with the measure
  that was never closed, and left in the list its next note looks in.
  The note after the empty line read it, or wrote its id into it. This
  is a tune as it is written every day (a tie or a slur left open at
  the end, an empty line, the next tune); only the slur ends a process
  that has no sanitizer, and not every time;
- two changes of clef in a row with no note between them (`[K:…][K:…]`)
  while a tuplet waits for the rest of its notes: the tuplet was deleted
  with the notes it had, and the line's lyrics read a note that was
  gone. (Without a tuplet the two clefs were put into a beam and then
  into the layer, an object with two parents: an assertion where
  assertions are on.)

Never back:

- a length too long for an int (`C4294967295`, and so for a rest and a
  space): it comes out below zero, and the loop that counts its dots
  never ended;
- a meter whose unit is too long for an int (`M:4/99999999999999999999`):
  below zero, and the MIDI writer never came back from working out which
  power of two it is.

And three reads that end nothing on the machines these were run on:

- `UTF8to32` (`src/vrv.cpp`), the converter every reader gives its texts
  to, took the second, third and fourth byte of a character without
  asking where the text ends. A lyric, a title or a chord symbol that
  ends inside a character of three or four bytes was read one or two
  bytes past its end. Found by the hostile ABC set under
  AddressSanitizer (2 of its 5,107 files); it is no fault of ABC's: 7 of
  56 MusicXML files with such a text in `<words>`, a lyric, a part name
  and a title report it on tb.11 too. A character the text ends inside
  is now left out;
- an `I:decoration` with nothing after it read the sign from past the
  end of the instruction's text (the tune's `!fermata!` was then four
  notes);
- a rest or a space of length 0 (`z0`) was divided by it, which ends the
  process on a processor that traps the division (x86-64, which the
  Android build has; not the arm64 these were run on, where the division
  gives 0, the number the patch gives).

What the patch does, in the same order: each of those loops is bounded
by its line, and what is open at the end of a line ends there; an inline
field is `[`, a letter, `:` (ABC 2.1, 3.3); a `!` that no other closes
on its line is passed over; a `]` with no chord open is passed over; the
lyrics' index is looked at first; a key of more than seven signs alters
all seven steps; a tempo with no number is given none, and its text runs
to the end where it is not closed; a tune begins at its `X` with a
number or without, its header ends at its key, be that the last line or
an empty `K:`, and a file with no tune in it is refused
(`ABCInput::Import` returns false, as `Toolkit::LoadData` expects of an
importer; each of the nine such files of the sets below ended the
process on tb.11 or was refused there too); the last child of a section
is asked for only where there is one; what `FlushControlElements`
deletes is taken out of the three lists first; a stack of elements with
no note among them goes to the layer as it is, and a tuplet that waits
is closed with the notes it has; a length below zero has no dots
counted; a meter unit below zero is none; a character is converted only
where the text holds all of it; the decoration sign is taken only where
the instruction has one; a length of 0 is not divided by.

**Also in patch 24, and no crash: a tune's key is its own.** The steps a
key alters are kept in two variables outside the reader, and a key with
no sharps or flats did not empty them. A tune in C or A minor read after
a tune in D was played with F sharp and C sharp: the next tune of the
same file, and the next file loaded by the same process, which in the
apps is every file after the first. The reader empties them where a tune
begins, at the `X` line that opens it. (As first built, any X field
emptied them, and one written inside a tune, `[X:2]`, took the key from
the notes after it: found by the review of tb.13.) It is here because
the case for a key of eight flats cannot stand beside the other ABC
cases without it (every tune in C after it was read in seven flats), and
because it is a fault a user meets. The parity gate could not see it: it
reads each ABC file in a process of its own.

Declared change of patch 24, for a file that loaded before: a tune with
no sharps or flats in its key, read after one that has some, is read in
its own key. `[`, a character that is no letter, `:` is no inline field
(`[|:` is a repeat's start; `[::` opens a chord, as `[:` did). Two
changes of clef in a row are no longer put into a beam that is then
thrown away: the ids of the objects built after them are those of one
object less, and a tuplet that waits for notes at that point is kept
with the notes it has, where it was deleted with them. A tempo of `inf`
or `nan` is none (it was kept, and no note of the tune was played). A
second tune that begins with an `X` with no number is a tune of its own.
A text, in any format, whose last bytes are the beginning of a character
of several bytes ends before them: it ended in a character made of
those bytes and of what lay after the text (for the first byte of a
two-byte character that was the text's own closing zero, so `caf` and
the byte C3 was read as "cafÀ" and is now "caf"). None of these is in
the 194 ABC files of the parity set, and no output of the 2785 scores
of the corpus changes.

**25. ABC repeats, the rest of what ABC 2.1 says.** tb.10 wrote the
start that a repeat end with no start means on the measure it stands
before, where that measure had no bar line on its left, and looked for
the place to go back to at the right of measures only.

- A tune whose lines begin with `|` is the ordinary way to write one,
  and gives the first measure of each line a left bar line: the start
  was not written, and the end went back to the beginning
  (`|: C | E :|`, `| G | A :|`, `| B |]` was C E C E G A C E G A B).
  The start is now written over whatever bar line the measure begins
  with; an end that stands there stays, as `rptboth`.
- A double bar met while the measure is still empty stands on the left
  of that measure (`C | E |`, then `|| G | A :|` on the next line), and
  was not a place to go back to. It is one, and so is the thick-thin
  `[|`, which was read as a bar line of one stroke.
- An end met while the measure is still empty (`C | :| E | G :|`) is
  the end of the repeat before it: it has the start that is meant
  written for it, uses up a start that was written, and the measure it
  stands on is the place the next end goes back to. Small and plainly
  right: the engine's own order already repeats at an end on the left.
- A line of music that begins with `::` was taken for an information
  field (its second character is a colon) and its measures were lost: a
  field begins with a letter.
- An ending sign took the character after its first digit with it.
  `[1C` lost its note; `[1"D"d` lost its quote, so that the letters of
  the chord symbol were read as notes, the notes after it as a chord
  symbol, and the last quote of the line opened a text that nothing
  closed (one of the exceptions of patch 24: `|[1"D"d4:|[2"G"g4|]`, a
  line as tune books have it); `[1[EG]` lost its bracket. ABC 2.1 (4.9)
  asks for no space after the sign. The sign is now `[`, its number, and
  further numbers with `-` between them (`[1-3`), and no more. This is
  about what stands after the sign only: first and second endings are
  still not read as such (known, below).

Of the two reviewers' 102 tunes with an answer in ABC 2.1, 76 play as it
says on tb.11 and 94 with the patches (first reviewer 62 and 70 of 75,
second 14 and 24 of 27); none that was right is wrong. The eight that
are left are the known ones below: five with endings, two with `|::`,
one whose last measure has no bar line.

Declared change of patch 25: the tunes described in its row. Of the 194
ABC files of the parity set 13 have a line that begins with a bar line;
in each the line begins `|:`, a written start, and none has a double bar
or an end at the left of a measure, a `[|`, or a line that begins with
`::`. 41 have an ending sign, each followed by a space, after a bar line
or first on its line. None changes, to the byte.

**26. A bare `Z`.** `Z` with no number is one measure of rest (ABC 2.1,
4.5). The digits after it were read with `atoi`, which gives 0 for none,
and given to a `<multiRest>`: a measure with no time, so that every note
after it started a measure early, and the tune came back a measure short
for each. MuseNote's own ABC export writes `Z` for an empty bar. It is
now an `<mRest>`. A `<multiRest num="1">` plays the same in every meter
tried (4/4, 3/4, 6/8, none) but is drawn with a "1" over the bar, as a
multi-measure rest is; an `<mRest>` is drawn as an empty bar is, is what
MuseNote's own notation rule says an empty bar is, and is what the
export was written from. `Z0`, and a number too long for an int (which
comes out as -1, and after which the notes of the tune were not played
where they stand), are read the same way. `Z1` stays a `<multiRest>` of
one, as it is written; `Z2` and up are as before.

Declared change of patch 26: 14 of the 194 ABC files of the parity set,
42 rests: `rests_ties_slurs.abc` (1) and thirteen of MuseNote's exports:
All You Need Is Love (5), Baby Blue (2), Beauty and the Beast (5),
Cavatina (6), Circle Of Life (4), Daniel (4), Fly away (2), Matchmaker
(1), My Sweet Lady (2), Princess Leia's Theme (3), The Song Is You (3),
Wonderful Land (2), Yellow Submarine (2). In each MEI the lines
`<multiRest xml:id="…" num="0" />` are `<mRest xml:id="…" />`, with the
ids they had, and no other line differs. The timemap of each changes
(and the MIDI of eleven), the number of notes of none. One before and
after: Wonderful Land, whose MusicXML original is 66 measures and 264
quarter notes long. Its ABC export read back on tb.11: 64 measures,
255.5 quarters. With the patches: 66 measures, 263.5 quarters.

**27. The cost of an order of play, counted while it is written.**
Patch 16 counts what following an order costs and does not follow one
over 1,000,000. It counted when the whole order stood in the document,
and both writers (`ExpansionMap::GenerateExpansionFor` for a score with
no order of its own, `MusicXmlInput::CreateExpansion` for MusicXML) had
added each reference with `PlistInterface::AddRefAllowDuplicate`, which
copies the whole list twice for every one. The ceiling bounded memory
and not time: a MusicXML file of 15 KB, sixty bars each marked ×100,
took 140 seconds in `loadData`, and the time grew with the fourth power
of the number of bars; 400 plain backward repeats took half a minute.

Each writer now gathers the references in an `OrderOfPlay` and gives the
list to the `<expansion>` once. `OrderOfPlay::Add` keeps the least that
following the order can cost: each section, by the times it is named,
squared (a section holds one element at the least, so this is never
more than the count of patch 16), and adds nothing once that is past the
limit. The limit is one constant, `OrderOfPlay::s_maxCost`, which
`Doc::ExpandExpansions` uses too. So no order that was followed is cut
short: where the least cost passes the limit, the cost does. The writer
stops when the least cost is past the limit and not when it has reached
it, so that what it leaves always costs more than is followed: a
hundred bars each a repeat of its own marked ×100 come to 1,000,000 to
the unit, and the bar after them is written too (a case holds it).

*What becomes of the order that is cut short.* It stays in the
document, the beginning of the order as far as it was written: an
`<expansion>` with 2,253 references for twenty bars each marked ×100
(20,810 by the signs), 10,365 for two hundred repeat ends in a row with
no start (20,300). `Doc::ExpandExpansions` counts it as it counts any
order, finds it over the limit (it was written until it was), and does
not follow it: the score is played as written, once through, with the
warning it had. An exported MEI holds the same short list; read back, it
is counted again and not followed again. It must not be taken for the
score's order by anything else, and a tag that raises the limit must
have such exports made again: a list cut at 1,000,000 could be within a
higher limit. (The engine writes the order of a score with none of its
own into the copy it plays from, not into the document it exports; in an
export the short list is there for MusicXML only, and with
`expandAlways`.)

The comment above the count in `src/doc.cpp` said 23,000 for the dearest
score and that a measure marked 2,000 times "is played as it is
written". It now says 30,000, that a marked repeat is read as at most
100 and then followed or not by its cost (a measure marked 2,000 times
is played 100 times), and that past the limit all repeats of the score
are dropped, not only the dear one.

Declared change of patch 27: none for an order that is followed. For
one that is not: the short `<expansion>` above, in the document
MusicXML's importer builds and in its MEI.

**28. MusicXML files that ended the process.** Older than tb.10, in
`MusicXmlInput`:

- a `<chord/>` on the first note of its layer: there is no note before
  it, and the last of an empty list was read. The note is now left out
  with the error the importer has for a chord whose start is not found;
- `std::stoi` and `std::stod` on a text of the file, which throw out of
  the library for a text that is no number or one too large: a rest's
  `<display-octave>` (`x`, 99999999999999999999; a rest with a type and
  one that is the whole bar), a metronome mark's `<per-minute>` (1e999,
  1e-999, four hundred digits), and a chord symbol's `<degree-value>`
  (`x`, nothing, too large). Such a number is now passed over: the rest
  gets no `oloc`, the mark no `mm`, the symbol no "add";
- a `<staves>` that is no number of staves (`x`, nothing, 0, -1, 32768,
  99999): the part was left with no staff at all, and its first note was
  put on the staff that was not there. A part has one staff at the
  least. (Found by the memory review of tb.10; reproduced before it was
  mended.)
- a part whose first measure does not begin with its `<attributes>` (a
  note, a rest, a `<harmony>` or a `<backup>` stands before them). A
  part's `<staffDef>`s, and the places of its staves in the table of
  octave lines (`m_octDis`), were made from the `<attributes>` the first
  measure begins with, and such a part got neither. Its pitched notes
  read the table one past its end (the read the attack on tb.11 found: a
  stale number there moved the note by octaves), and an octave line
  written in it was passed over. With no `<staffDef>` for a staff that
  holds notes, the engine's score-definition pass read the one that was
  not there: the process ended for a second or later part, and for a
  part of two staves. Only a score of one such part of one staff loaded,
  by the `<staffDef>` the importer gives a score that has none at all,
  which carries neither the part's name nor its instrument. Every staff
  of a part now has its `<staffDef>`, of five lines where no
  `<attributes>` said how many, and its place in the table, made by the
  lines that made them before (moved into one place and called from
  two). This is the cause, so the read of the table needs no check of
  its own: a staff's number is never past it.

Declared change of patch 28: such a file loads. For a file that loaded
before: a score of one part of one staff whose first measure does not
begin with its `<attributes>` has the part's id, name and instrument on
its `<staffDef>` (`<staffDef xml:id="P1" n="1" lines="5">` with its
`<label>`, where it was a `<staffDef>` with an id of its own and no
name), an octave line in it is read, and the seeded ids of what the
importer builds after the `<staffDef>` are other ids, since it is now
built first. No score of the corpus is such: no output of the corpus
changes.

**29. A meter whose unit is below one, in the MIDI writer (35a5f9173).**
`MidiMessage::makeTimeSignature`, in the midifile library inside the
engine, works out which power of two a meter's unit is by shifting the
unit to the right until it is 0: `while (bottom >>= 1) base2++;`. A
number below zero stays below zero when shifted, and the loop never
ended. Patch 24 keeps ABC's own unit from coming out below zero; the
review of tb.13 reached the same loop from MusicXML, by a `<beat-type>`
of -1 or one too long for an int, and the builder had declared it from
MEI. Such a score loads, is drawn and has a timemap, and its MIDI never
came back: in the apps it opens and cannot be played. The loop now
shifts while the unit is above 1, which gives the same power for every
unit of 0 or more, and 0 for one below. No output of the corpus changes,
nor of any score whose meter's unit is 0 or more. Regression test:
`test_midi_document_engine.cpp`, one case: the units `-1` and
`-99999999999999999999` from MusicXML, and the power of two the MIDI
gives the units 1, 3, 4 and 8, which no case read before (a loop that
counted one power too many passed every case). Three deliberate breaks
of the loop, each caught: the old loop (the case does not come back),
one power too many, and the unit less one. Carried because the loop is
in the engine's own copy of that library, as upstream Verovio has it.

**Amendment of patch 19 (4c6f77118).** Patch 27 makes the two writers of
an order stop once its least cost (each child by the times it is named,
squared) is past the limit: what they leave is the beginning of the
order, which the engine does not follow. Patch 19's export wrote that
beginning as the score's order, the list and a label for each child. It
now counts the same least cost and writes no order at all once it is
past the limit (`orderOfPlay` in `src/hum/humlib.cpp`, +18 / -0; the
number is written there again, as humlib is built without the engine's
classes). An order within that count is the whole order the file says,
and is written, whether or not the engine follows it: the engine also
weighs each child by its elements. No order of the corpus is near the
limit: the export of no score changes. One case (a section named 1,000
times is written with its list and its labels; one name more, and no
order is written); four deliberate breaks of the new lines, each caught.

**Known, not changed.**

- *ABC, first and second endings* (`[1`, `[2`, `|1`, `:|2`) are passed
  over: both are played each time. 40 of MuseNote's 183 exports in the
  parity set hold `[1`. Five of the reviewers' tunes.
- *ABC, `|::` and `::|`* mean three times in ABC 2.1 and are read as
  twice. Two of the reviewers' tunes; a case says so.
- *ABC, the last measure of a tune with no bar line after it* is not
  read: `C D E F | G A B c` plays four notes. One of the reviewers'
  tunes (`C :: E`).
- *ABC, a line that begins with a letter and a colon* is an information
  field, as ABC 2.1 has it: `c:| …` loses its measures.
- *ABC, a tie* is written with a start that names no note (the `#` is
  missing): the tied note is struck again.
- *ABC, `K:C bass`*, a key followed by a clef named without `clef=`, is
  read as C flat major: the `b` of "bass" is taken for a flat. `K:G bass`
  is G flat, `K:bass` seven flats. `K:C clef=bass` is read right.
- *ABC, a second tune's default note length* is worked out from the
  first tune's meter.
- *ABC, `[::`* opens a chord (a `[` before the dots of a bar line is not
  known as part of the bar line).
- *ABC, a rest of more measures than the engine's clock holds*
  (`Z2147483647`): the notes after it are not played after it.
- *ABC, a file whose lines end in a carriage return alone* has no line
  the reader knows, and is refused (it ended the process).
- *The cost of an order*: past the limit all repeats of a score are
  dropped, not only the dear one, and a repeat marked more than 100
  times is read as 100. An order within the limit can still be slow:
  3,000 double repeats in a row (33 KB of ABC, cost under the limit) take
  28 seconds for the timemap, on tb.11 and with the patches. The
  Humdrum reader adds a file's own expansion list as the two writers
  did (20,000 labels in one list: 1.7 seconds).
- *An order of play that an MEI file writes itself* is counted as it
  was: patch 27 is about the two writers of the engine. What the memory
  review of tb.10 found there stands, and is the same on tb.9 (its
  runs; five of its files run again here end the process with the patches as
  on tb.11): an
  `<expansion>` that names itself, or two that name each other, end the
  process at the timemap (the stack runs out); a chain of them, each
  naming the next twice, is counted as cheap and takes gigabytes; an
  order that names a section and then the section that holds it, or
  something that is no section, ends the process; the count walks the
  document once for every different reference (5,000 sections each
  named once: 5 seconds more than tb.9); it is kept in a `size_t`,
  which is 32 bits on armeabi-v7a, where 4,096 times a section of 256
  elements counts as nothing; and ids of thousands of characters are
  counted as short ones (14 KB: 1.2 GB).
- *A staff of very many lines, a part of very many staves*: the
  engine's time grows with the square of them (40,000 lines: 10
  seconds; 4,000 staves: 200 seconds), from any format; in ABC one
  header line is enough (`K:stafflines=99999999999`, found by the review
  of tb.13). A meter unit below zero, which stood here, never came back
  from the MIDI writer from any format: patch 29.

**The gates.**

Parity gate (`tool/parity/run.sh`, then `compare.sh` against the dump
of tb.11): 19930 outputs compared, 14 differ, the 14 ABC locator exports
of patch 26 named above, each by its `<mRest>` lines and nothing else;
seeded ids on a fresh thread deterministic for 2785 of 2785. So the
SVG, timemap, pitch map, MIDI and MEI of every score of the corpus are
as on tb.11 to the byte, and with them the order every score is played
in. The gate does not play its locator inputs: the timemap and MIDI of
its 194 ABC, 189 Humdrum, 8 PAE and 3 GABC inputs were set beside
tb.11's one by one: 380 the same, the 14 not.

Native tests (`verovio_engine_tests`, 115 cases and 3214 assertions; 90
cases on tb.11): all pass, in one process and each in a process of its
own, Release and under AddressSanitizer with no report; and so on a
fresh copy of tb.11 with the five patches applied in order (each patch
builds on the ones before it). Of the 25 new cases 22 fail, end the
process or do not come back on tb.11 (the stage sources built with the
new test files, in a third directory): 21 without a sanitizer (13 fail,
7 end the process, 1 does not come back), and one more under
AddressSanitizer (what an empty line leaves in the reader's lists: a use
after free). The other three hold lines of tb.10 that no case held: the
white-space field with a value long enough for the sanitizer to see,
the limit to the note, and a stop whose number no open line has.

Deliberate breaks (`mut12.py`: every line and condition of the five
patches, and the ten breaks of tb.10's lines that its reviews found
passing every case; in a second copy of the tree with build directories
of its own, one of them with AddressSanitizer for the breaks that bring
back a read out of bounds): 112 tried, 106 caught, 6 not. Of the ten of
the reviews, nine are caught: seven by the ABC cases with two bars
between ends, lines that begin with a bar line, `::` last and first on
a line and a second tune, the limit by the cases at 1,000,000 and
1,000,004, the white-space field under the sanitizer, the number of
another staff's line by a case of its own. The tenth is the same
program (the octave stop's line, under Corrections). The other five
that are not caught:

- a rest and a space of length 0 divided by it (two): on arm64 the
  division gives 0, the number the patch gives, so the two are one
  program on the machine these ran on. The lines are for x86-64, where
  the division traps; no x86-64 build was run;
- the ending sign's numbers looked for from its second character: the
  same program, since the sign is taken only where its first character
  is a digit;
- two stops that save time and nothing else: the engine's own writer
  going on through what was repeated on the way once the order is full,
  and MusicXML's importer going on through its loops. The output is the
  same to the byte. The time is not: 20,000 repeat ends in a row, 3.0
  seconds for the timemap against 5.5; 3,000 bars each marked ×100, 1.4
  seconds to load against 9.9; both grow with the square of the bars. A
  case that held them would be a case with a clock.

ABC inputs, one process each, with the first page, the timemap, the
pitch map, the MIDI and the MEI asked for and the MEI read back. The
count is of the inputs that end the process, are reported by the
sanitizer or an assertion, or do not come back:

| ABC inputs | files | tb.11 | tb.11, sanitizer | patches | patches, sanitizer |
|---|---|---|---|---|---|
| The second reviewer's spellings of colon, bar, the two brackets, space and a note in three places of a tune (`fuzzabc.py`) | 4662 | 1529 | 1529 | 0 | 0 |
| First hostile set: one fault each by hand, one hostile token in five places of a tune, header fields with hostile values, 2,500 lines of tokens drawn at random | 5107 | 2711 | 2724 | 0 | 0 |
| Second hostile set: ending signs with all that can stand against them, texts that end inside a character | 1983 | 888 | 936 | 0 | 0 |
| The memory review's own set | 6059 | 622 | not run | 0 | 0 |

With the patches nine of these files are refused by the importer (no tune in
them: an `X` and no key, nothing at all, a file with no line end the
reader knows); six of the nine ended the process on tb.11 and three
were refused there. Every other file loads, and the MEI of every one
that loads is read back by the engine (on tb.11 the export of 135 was
not).

MusicXML inputs for patch 28, the same way:

| MusicXML inputs | files | tb.11 | tb.11, sanitizer | patches | patches, sanitizer |
|---|---|---|---|---|---|
| The files named by the attack on tb.11 and by the memory review | 8 | 7 | 8 | 0 | 0 |
| First set of variants: `<chord/>` with no note before it, numbers that are none, notes before `<attributes>`, `<staves>` | 90 | 36 | 38 | 0 | 0 |
| Second set: parts that do not begin with their `<attributes>` in every place and with every thing first, octave lines in them, texts that end inside a character | 108 | 32 | 51 | 0 | 0 |

The slow files of the reviews, and orders near the limit on both sides
(seconds for `loadData` and for the timemap, peak memory; the machine
was shared, and under load while these ran):

| File | Size | tb.11: load / timemap / MB | patches: load / timemap / MB | Played, patches |
|---|---|---|---|---|
| MusicXML, 60 bars each a backward repeat marked ×100 | 15 KB | 115 / 17 / 270 | 0.04 / 0.01 / 12 | 60 notes, as written |
| the same, 100 bars | 25 KB | not back in 200 s | 0.04 / 0.02 / 14 | 100, as written |
| the same, 3,000 bars | 785 KB | not back in 200 s | 0.97 / 0.26 / 137 | 3,000, as written |
| MusicXML, 400 plain backward repeats | 93 KB | 31.7 / 5.1 / 153 | 0.18 / 0.10 / 27 | 400, as written |
| the same, 2,000 | 497 KB | not back in 200 s | 0.68 / 0.25 / 99 | 2,000, as written |
| Humdrum, 400 repeat ends with no start | 4.3 KB | 0.13 / 28.8 / 157 | 0.12 / 0.10 / 27 | 400, as written |
| MEI, 20,000 repeat ends with no start | 2.4 MB | not back in 200 s | 6.2 / 2.1 / 728 | 20,000, as written |
| MEI, 82 ends, cost 1,000,000 | 10 KB | 0.12 / 5.1 / 101 | 0.03 / 0.87 / 103 | 3,878, followed |
| the same with one note more, cost 1,000,004 | 10 KB | 0.04 / 0.15 / 13 | 0.03 / 0.02 / 12 | 92, as written |
| MusicXML, one bar of 48 notes ×100, cost 1,000,000 | 6 KB | 0.01 / 1.05 / 99 | 0.02 / 0.34 / 98 | 4,800, followed |
| the same with 49 notes, cost 1,020,000 | 6 KB | 0.01 / 0.06 / 10 | 0.01 / 0.01 / 9 | 49, as written |
| 17 parts, a 32-bar chorus ×8 (the first reviewer's) | 665 KB | 0.69 / 3.8 / 337 | 0.80 / 4.3 / 353 | 35,904, followed |

103 files in all (the two reviewers' 85, 18 of mine). For the 90 that
came back on tb.11 the timemap and the MIDI are the same with the patches to
the byte, followed or not; the 13 that did not come back in 200 seconds
are each played as written with the patches, a note for a bar.

**Corrections to earlier entries.**

- **tb.10, patch 11 (octave lines)**: "in a part of one staff a line ends
  where it did" is not true in three cases. With two numbered lines open
  at once on one staff, each now ends at its own stop (tb.9 ended both
  at the first), and the staff's notes are set back at the first stop,
  so the note between the stops lies under a line without being moved;
  its sound was wrong on tb.9 too. A `continue` with no line open no
  longer starts a line (tb.9 drew one from there, always "above"). And a
  stop with a number takes a line of that number that still waits for
  its first note on another staff: tb.9 kept that line. No code is
  changed for these: the second is tb.9's guess taken away, the third is
  the rule doing what it says for the file whose stop is that line's
  (left alone, the line would run to the end of its part, the fault
  patch 11 was written against), and two octave lines at once on one
  staff is no notation.
- **tb.10, patch 15**: "ABC's repeats read as ABC says" was true of an
  end with no start in a tune of one line with no bar line before its
  measures, and of the double repeat inside a line. With patch 25 it is
  true of the tunes above as well, and still not of first and second
  endings, of `|::` as three times, or of a last measure with no bar
  line.
- **tb.10, patch 16**: a marked repeat is read as at most 100 and then
  followed or not by its cost; "a measure marked 2,000 times … is played
  as written, once through" is true only where 100 times is over the
  limit. Past the limit every repeat of the score is dropped. The
  ceiling bounded memory and not time until patch 27, and for an order
  an MEI file writes itself it bounds neither (above).
- **tb.10, patch 13 (Humdrum export)**, known and not changed here: a
  staff that transposes by more than an octave (tenor and baritone
  saxophone, bass and contrabass clarinet) is exported by whole octaves
  only, its notes and its key (`Convert::transToBase40` has no entry
  past an octave; the engine's own reader makes the same omission, so
  the file reads back as written, and any other Humdrum program gets
  notes a tone or more off). A key held by the `<scoreDef>` of a score
  whose `<staffDef>` transposes is not moved. A concert key past seven
  signs is not written.
- **tb.10, the comment above the count in `src/doc.cpp`**: corrected by
  patch 27 (23,000 was 30,000; "played as it is written" was 100 times).
- **tb.10, one line of patch 11 that no case holds, and none can**: the
  octave stop's `if (!named) m_octDis[staffNum] = 0;`. Taken out, every
  case passes, and 3,063 MusicXML files with octave lines (3,000 drawn
  at random for this, with numbers, staves, stops with no line and two
  lines at once; the reviewers' 63) give the same MEI and the same
  pitches. It is the same program without it: a staff's notes are moved
  only while a line is open on it, a stop that no number names closes
  every line open on its own staff, and the loop that closes a line sets
  its staff back. The line is left as it is.

**The review of tb.13.** A second engineer, who had not written the
patches, reviewed tb.13 as it was first put together: its code, then
18,233 ABC files made for it (every token alone, in pairs and in threes;
rich lines cut at every place; 28 fields by 41 hostile values, in the
header, the body and inline; 1,440 ways one tune follows another; 324
shapes of lyrics), 390 MusicXML files, 85 orders of play at and around
the limit, and eleven deliberate breaks of its own. Of the ABC files,
2,165 end the process on tb.12 and load on tb.13, 81 do not come back on
tb.12 and load on tb.13, and 400 end it on tb.12 and are refused on
tb.13 (they hold no tune); of the MusicXML files, 55 end the process on
tb.12 (32 by a segmentation fault, 23 by an exception out of the
library) and load on tb.13. Every order of play is followed, or played
as written, at the same point on both, with the same timemap and MIDI to
the byte; the slow ones come back at once (60 bars each marked ×100: 67
seconds to load and 11 for the timemap on tb.12, 0.04 and 0.02 on
tb.13). What it found:

- *An X field inside a tune emptied the tune's key* (patch 24 as first
  put together): `[X:2]` or `[X:]` in a tune in D, and the notes after
  it were played in C (327 of its files). ABC has no X there, and the
  reader takes it as any other field. Mended (patch 24, above), and held
  by a case.
- *The MIDI writer's loop*: mended for every format (patch 29), where
  patch 24 had kept ABC from reaching it.
- *Four deliberate breaks that no case caught.* One takes the
  instrument away from every MusicXML part of one staff (it is put on
  the staff where patch 28 makes the staff's definition): a case holds
  it now. The other three are the same program for every file that is
  not malformed in one way each: a header line that is a `K` alone, or a
  `K` and one character other than `:` (the break takes it for the key,
  the patch reads on to the key); `[`, a character that is neither a
  letter nor `|`, and `:` (the break takes `[::` for a field, the patch
  opens a chord: both wrong, and declared above); and a text whose last
  character is cut (the break reads the bytes the cut character leaves
  as a character of their own: none, or U+0000, which no output of the
  case shows; only where one of them is no byte of a character's
  middle is it a letter the patch leaves out).
- *The comment of the amendment of patch 19* said more than the code
  does (that no order the engine does not follow is written); it says
  what the code does now.
- Two changes it measured, declared here: a `<staves>` of 65,538 or
  -65,534, which tb.12 read as two staves (the number cut to 16 bits),
  is no number of staves now, and the part has one; a note written for
  its staff 2 stands on staff 1, with `staff="2"`, at the same pitch. A
  second `X` with no number inside a header begins a tune of its own
  (the rule of patch 24), with no title: the title read before it is
  the first, empty tune's.

Known, from the review, and not changed (each the same on tb.12; for a
later tag):

- an ABC tuplet whose numbers are too long for an int
  (`(3:99999999999`): its notes are hundreds of millions of quarter
  notes long, and a load of the tune's MEI or of its Humdrum export
  does not come back;
- the Humdrum reader's table of the accidentals of a bar holds ten
  octaves (`analyzeKernAccidentals`, `src/hum/humlib.cpp`), and a note
  above them is read past the table's end: a `**kern` note of the tenth
  octave or above (`4cccccccccccccc`), and so the Humdrum export of a
  MusicXML note of `<octave>10</octave>`, read back. The hardened build
  stops there; a sanitizer build reports a read of the heap;
- a MusicXML part whose first measure begins with a note loses the
  `<transpose>` of its later `<attributes>`: it plays as written (C and
  E, where the same part that begins with its attributes sounds B flat
  and D);
- an ABC order of play just within the limit can still be large to
  follow: 2,000 bars of 120 quarter notes, each repeated, are 480,000
  notes, 130 seconds and 3.8 GB, on tb.12 as on tb.13.

**On tb.13.** The same toolchain; Release, and AddressSanitizer with the
standard library's checks on (`_LIBCPP_HARDENING_MODE_DEBUG`). Native
tests (`verovio_engine_tests`, 174 cases and 5544 assertions; 146 on
tb.12): all pass, in one process and each in a process of its own, and
under the sanitizer with no report. Deliberate breaks of what was added
in integration and after the review: ten, each caught (two of the key,
three of the MIDI writer's loop, one that takes the instrument away,
four of the export's amendment). Parity gate, tb.12 against tb.13: 19930
outputs compared, 14 differ, the ABC locator exports of patch 26, by
their `<mRest>` lines and nothing else; seeded ids on a fresh thread
deterministic for 2785 of 2785. Measured apart over the 2785 scores, as
for tb.12: the export read back the way an application opens a file, and
the text as it is written, are as on tb.12 score for score. The audit of
log formats (`tool/log_format_audit.py`): 299 engine sources, 0 calls.

### tb.14: patches 30 to 49

Two sources. Patches 30 to 40 and 44 to 49 are faults a file a user can
open meets: the list the review of tb.13 left (above, "Known, from the
review"), the faults three builders found while they mended it, and what
the integration of their work found. Patches 41 to 43 are MuseNote's
plan V3_2_0_13 ("Every bar of a song is played"): the order of play the
MusicXML importer builds left out bars of 35 of the 2,759 scores of the
corpus, 484 notes drawn and never heard, and three of its causes are the
importer's. Each patch was built and measured on tb.13 with the patches
before it; each commit's message holds what it found, what it does and
what it changes, and the cases named below hold it.

**30 to 32. MEI.** An `<expansion>` that names itself, or two that name
each other, or names a layer, staff or note and then a section, ended the
process (932 of 7,254 orders made for it) or never came back (334); a
copy of a copy was written while it was read (30; an order may name a
section, an ending, a measure, another expansion, or an editorial
element at their level, and nothing inside a measure). The cost of an
order of play walked the document once for each section it named (5,000
sections: 27.9 s), counted an id of 14,000 bytes as 1 (280 MB more for
the timemap), counted an expansion it names as one element whatever it
plays (sixteen nested ones played a section 65,536 times at a cost of 4,
and never came back, on tb.13 too), and its products could wrap (31). A `<staff>` whose `@n`
has no `<staffDef>` ended the process at load (32). Cases:
`test_tb14_M_engine.cpp`.

**33 to 37. Humdrum.** The reader's tables of accidentals and linked ties
were read and written past their ends for a note of octave 10 or more,
or an ornament outside them (33); `HumGrid::addLastMeasure` read an
empty list (34); an order of play of 100,000 labels was stored in
quadratic time and never came back (35); a `**vvdata` token of 3,000
words made a pass over the document for each word (36: a token of more
than 64 words, a word being what stands between spaces, is one verse);
and each line
was copied once for every character read from it (37: a line of 2 MB
never came back). Cases: `test_tb14_H_engine.cpp`.

**38 to 40. ABC, any format, MusicXML.** An ABC tuplet whose number does
not fit an int, or of no notes, is none (38). A staff of fewer than 0 or
more than 32 lines has five, from any format (39: two billion lines
never came back; generated code, carried again at a regeneration of
libmei). A MusicXML part that begins with a note has the transposition
its first `<attributes>` give (40: it played as written), and the steps
of a transposition with an `<octave-change>` are its `<diatonic>`'s and
the octave, where upstream took the `<chromatic>`'s semitones (a bass
clarinet said a tenth for a ninth; MuseNote spells sounding notes from
`trans.diat`): declared, by that attribute alone, and for none of the
corpus, whose seven parts with an octave change transpose by whole
octaves, where the two readings agree. Cases:
`test_tb14_X_engine.cpp`.

**41 to 43. The order of play of a MusicXML score.** All three are in
`MusicXmlInput::CreateExpansion`, and each changes the order of play of
scores of the corpus by design; only their `<expansion plist>`, timemap
and MIDI change, no id moves, no pitch changes, and the page is the
same.

- 41: an ending with a blank number (MusicXML 4.0: there is an ending,
  the writer could not tell which) is the pass after the last, and one
  ending drawn as two brackets with one number is played whole. Both
  were never played: 15 scores, 99 notes. 19 scores change, three of
  them with no note lost before (a first ending's second bracket is
  heard on the first pass too, in two; a "1st time only" bracket on
  pass 1 as well, in one).
- 42: an ending numbered like one before it, after that one's repeat
  (the file contradicts itself; in three of the six the bracket's text
  says the right number), is the next pass, where it was never played:
  7 more scores, 46 notes.
- 43: a `<sound dalsegno>` looks only among segnos and a `tocoda` only
  among codas, as MusicXML pairs them, and a segno and a coda in one
  measure both count: 2 more scores (Ma Que Nada, Oblivion), whose
  D.S. named a coda's label and jumped forward over 194 notes.

With the three, 145 notes in 12 scores are still not played, each the
file's: a coda reached with no To Coda (4 scores), and bars no reading
of the file reaches or that follow its Fine (8). Jumps written only as
words ("D.S. al Coda", 67 spellings in 113 scores) are not followed:
words are presentation in MusicXML, `<sound>` is playback. A coda's
repeat after a jump back is not taken, as MusicXML's `after-jump`
default and upstream say (measured, not built: 4 scores would play 15
more notes, and 6 that lose none would play a coda's repeat twice).
Cases: `test_tb14_order_engine.cpp` (eleven orders, each pinned).

**44. The engine's fractions.** `vrv::Fraction` multiplied its int terms
before it reduced, and a time or a duration whose terms passed an int
wrapped: a bar's first tuplet of 32,768 notes put a time before one it
follows, 1,000 bars of partial tuplets of 251 gave times below zero and
a MIDI of 268,946,750 ticks. Each term is taken in 64 bits and reduced
before it is stored; a result that still does not fit is the fraction
nearest to it toward zero that does, so nothing wraps and the order of
exact results is kept. A note's dots and its own ratio are taken in
fractions too. Declared: the timemap of Wave, whose 488 entries are in
time order now (four were out of it); an element of `@num="0"` in a
tuplet (no valid MEI) lasts as its tuplet says, where the 0 took the
tuplet's ratio away too; a time past what the terms hold is the largest
they hold, 2,147,483,647 quarter notes in the timemap, where a note that
starts and ends past it has no length. Cases: `test_tb14_F_engine.cpp`.

**45 to 47. Found while the export and the readers were measured.** The
Humdrum export of a chant read from GABC (all three of the parity set's)
and of a mensural MEI with its clef in the layer ended the process; a
score of neume notation, which the converter cannot read, is refused
(45). An MEI `<staffDef>` with no `@lines` kept the unset value, and
layout and drawing overflowed with it in six files (46). The timemap of
an MEI file with a hidden ossia staff read a null staff definition (47).
Cases: `test_tb14_N_engine.cpp`.

**48 and 49. Found in the integration of tb.14.** `ScoreDef::Reset` left
the flag `m_insertScoreDef` unset, and the first measure of a chant or a
mensural score read it (48; the sanitizer run of the chant cases of
`test_tb14_N_engine.cpp` holds it). The MusicXML importer kept a tuplet's
numbers in a `short int`: 3 in the time of 40,000 was timed as 3 in the
time of 1 (49; a case in `test_tb14_X_engine.cpp`).

Known, and not changed (each the same on tb.13; for a later tag):

- humlib's own fraction, `HumNum` (`src/hum/humlib.cpp`, about 70
  operators), multiplies its int terms before it reduces, as `Fraction`
  did before patch 44: the Humdrum export of an ABC `(3:999999999:3abc`
  or of an MEI tuplet of `numbase="999999999"`, read back, does not come
  back (the engine's own times of both are exact);
- the MIDI writer makes a tick an int from a double
  (`src/midifunctor.cpp`, the note on and off of `GenerateMIDIFunctor`):
  a time past 17,895,697 quarter notes does not fit (UBSan:
  float-cast-overflow);
- the mensural duration functions multiply ints before they make a
  fraction of them, and the mensural-to-CMN conversion takes a remainder
  in an int: mending them means carrying a `Fraction` through those
  functions, a patch of its own;
- a MusicXML transposition given after the first `<attributes>` of a part
  is read nowhere (patch 40 reads the first);
- the rules of patches 41 and 42 play a pass that no number of a file
  names where the file contradicts itself: Home Among The Gum Trees
  (endings 1, 2, 3 and then a second 1, with no repeat after the 2 or the
  3) plays bars 2 to 16 a fourth time to reach the last bracket, and The
  Corner Grocery Store (endings "1, 2, 4" and "3", then a blank "Fine"
  bracket that repeats) a fifth verse; tb.13 played neither bracket. Two
  shapes no score of the corpus has go the same way: an ending numbered
  like one before it with other endings between, and a group whose first
  ending opens a repeat of its own right after another group (tb.13 left
  out that group, tb.14 plays the group before it again);
- older faults of the same importer that tb.14 leaves as they were: an
  ending `1-8` is read as 1 and -8 (Chan Chan plays two passes, not
  eight), and a first ending whose repeat sign stands outside its
  bracket is played on the second pass too (Chicken Dance, I Can't Make
  You Love Me);
- what the native cases can see: patch 48 only under UBSan (a chant or
  mensural case run with it), patch 37 only as a case that does not come
  back, and patch 31's walk only as a time bound (1.5 s) that a loaded
  machine can miss with the patch in.

**The review of tb.14.** A second engineer, who had not written the
patches, reviewed the twenty as first put together: their code, the
claims of each commit against runs on tb.13 and tb.14 in Release and
under the sanitizers, the 28 scores whose order changes bar by bar, and
inputs of its own. It found no crash, hang or sanitizer report that
tb.14 brought, and the 28 lose no bar tb.13 played (their pages are the
same to the byte). What it found, and what became of it:

- *Nested expansions past the cost* (tb.13 too): sixteen expansions each
  naming the next twice, a file of 1.5 KB, never came back. Mended in
  patch 31, and held by a case.
- *An order that names a `<choice>`* was passed over by patch 30, where
  tb.13 played it: an edition's choice and what it chooses between stand
  where a reading does. Mended in patch 30, and held by a case.
- *Words counted as spaces* by patch 36: forty words two spaces apart
  were one verse, where tb.13 split them into forty. Mended, and held.
- *The steps of a transposition with an octave change* (upstream, older):
  patch 40 moved the line that writes them, and now wrote them for parts
  that begin with a note too. Mended in patch 40, and declared above.
- *Three claims of the commits* that runs contradicted, now said as the
  code does: an order that names a section with and without its `#` (31),
  an element of `@num="0"` in a tuplet and the largest time (44).
- *What the rules of patches 41 and 42 make of two files that contradict
  themselves*, declared above, and left as they are.

Each mend was broken on purpose and its case caught it; the gates below
were run again on the series with the mends.

**On tb.14.** The same toolchain; Release, and AddressSanitizer with
UBSan and the standard library's checks on
(`_LIBCPP_HARDENING_MODE_DEBUG`). Native tests (`verovio_engine_tests`,
220 cases and 6,685 assertions; 174 on tb.13): all pass, in one process
and each in a process of its own, and under the sanitizers with no
AddressSanitizer report. UBSan reports two lines, both in
`include/vrv/boundingbox.h` (102 and 103: `Stem::CompareToElementPosition`
adds an unset bounding box, in layout), from three cases of tb.13 of a
staff in two voices: the same on tb.13, in code no patch touches; left.
Deliberate breaks: each builder's, patch 49's in integration and the
four of the review's mends, caught,
except seven of the 27 of patch 44 that no case can hold, because no
timing path reaches them: a quotient's numerator and a remainder in an
int (only layout and the mensural conversion divide by a fraction or
take a remainder), an equality in an int (both sides wrap alike), a
negative denominator kept (only a negative `@num` divides by one), the
early exit at the bound (equivalent by design), the sign of a negative
result that does not fit (none is made), and the constructor without
`Fit` (its inputs are small, and every result after it is fitted).
Parity gate, tb.13 against tb.14: 20,320 outputs compared, 169 differ:
the 28 scores of patches 41 to 43 (their MEI by its `<expansion plist>`
and nothing else, their timemap, MIDI and pitch map, and their two
locator exports; the pitch maps gain the 1,338 notes now played and no
pitch changes), and the timemap of Wave (patch 44, in time order);
seeded ids on a fresh thread deterministic for 2785 of 2785. Measured
apart, one process for each of 3,171 inputs (the 2,785 scores and the
parity set's ABC, Humdrum and GABC): the Humdrum export, read back with
the default options, plays exactly as the score for 2,834 on both; the
export differs for the 28 scores alone (each reads back exactly on
both) and for the three chants, whose export ended the process on tb.13
and is refused on tb.14. MuseSync's 24 bundled songs: the same on both.
The audit of log formats (`tool/log_format_audit.py`): 299 engine
sources, 0 calls.

### 50. The signs of the sounds a MusicXML page would not show (tb.15)

Patch 18 gives a MusicXML note with no `<accidental>` the sound its
`<alter>` says, and draws nothing new: from tb.11 on, 1,336 notes in 160
of the 2,765 MusicXML scores of the corpus (and 482 in 30 of MuseNote's
scales, whose files have written their signs since) sounded otherwise
than their page reads. MuseNote mended the page in its own code: a pass
over the engine's MEI wrote the signs, and its reader loaded the score a
second time from that text (MuseNote's plan V3_2_0_09; on a phone 250 to
360 ms more per open, where the signs were the only reason for it).
MuseSync, which uses this engine too, had no such pass. The importer is
where a reader decides what a MusicXML file shows: it writes the signs
now, and MuseNote's pass is gone (MuseNote's V3_2_0_22).

**The rule** is MuseNote's (V3_2_0_09, R1 to R12, with its owner's
decisions of 2026-10-15 and 2026-10-20), ported from its Dart reading of
the page and its pass, which were its specification:

- Bar by bar; in a bar staff by staff; on a staff voice by voice, each
  from left to right; the notes of a chord in their order; a grace note
  where it stands.
- A line (a staff, a voice, a pitch name, an octave) reads as its staff's
  own key at the start of a bar (a key change in the score's definition
  is every staff's; one in a staff's definition, or in a layer, is that
  staff's), then as the last sign written on it.
- A note sounds as its sounding accidental says, else as its written
  sign, else natural. One whose line reads otherwise gets the sign of its
  sound, which then counts as written: the first note gets it, later ones
  are covered, one that goes back gets its own.
- A note that sounds as its own voice reads it gets its sign when another
  voice of its staff shows a sign of another sound on its line in the bar
  (signs a musician may not strictly need, but no note read wrong in any
  order of the voices).
- A note a drawn tie holds (from a note of its pitch name, octave and
  sound, not itself) reads as that note, unless a sign before it on its
  line in its bar says another sound; it gets no sign for another voice.
- Two sounds on one line of a chord (of its printed notes): each note
  without a sign gets one, unless a note of the chord on the line shows
  that sound.
- Left alone, and counted in a warning: a note that is not printed, that
  has not exactly one accidental object, or that sounds as no sign says
  (a quarter tone).

**What it writes**, on the `<accid>` the importer built for the note: the
written sign (`n`, `s`, `f`, `x` for a double sharp, `ff`), the sound left
as it is (a natural, which has none, gets `accid.ges="n"`), and the
`glyph.auth` and `glyph.name` the importer carried taken off (kept, the
glyph would be drawn in place of the sign, the wrong one once the score is
transposed). No object is built or removed. The walk runs at the end of
`MusicXmlInput::ReadMusicXml`, before the repeats are written out (a copy
of a bar carries its signs) and before the document is paged; a
transposition at load moves each sign with its note.

**Measured** (tool/parity, tb.14 against tb.15, and MuseNote's Dart pass
of tb.14's exports as the reference):

- The MEI export of every MusicXML score of the corpus, in all three
  forms (the editor's, the canonical, the canonical with an id on every
  note: 3 × 2,765), is byte for byte the text MuseNote's pass made of
  tb.14's (the export's date aside).
- 640 outputs differ, exactly those of the 160 scores: the page, the MEI
  and the two locator exports of each. Every other output of the parity
  set is the same, the MIDI, pitch map and timemap of all 2,785 scores
  among them; seeded ids are the same on a fresh thread (2,785 of 2,785).
- Each of the 1,336 signs is drawn, with its glyph, and none of them was
  before; the number of accidentals drawn grows by exactly the signs; the
  notes, accidentals, rests, chords and measures drawn keep their ids and
  their order.
- Against MuseNote's second load of the passed text the pages differ: a
  load from MEI draws otherwise than a load from MusicXML anyway (38 of 40
  scores with no sign), and the objects the engine makes while laying out
  (a system, a clef, a key or time signature at the start of a line, an
  expansion's end) take other generated ids. Nothing stored by the apps
  is keyed to those (V3_2_0_09, step 3).
- The import of the corpus's ten largest files takes 1.04 to 1.08 s
  against 1.01 to 1.07 s.
- `tool/log_format_audit.py`: 0 calls.

**Cases**: `test/native/test_tb15_signs_engine.cpp` in MuseNote's
`corelib/verovio` (15, a small MusicXML score each); 11 deliberate breaks
of the walk, each caught. Two cases of patch 18 that pinned "nothing more
is drawn than the file writes" now say the sign is drawn. MuseNote's own
cut bars of the songs stay in its monorepo; the corpus check holds them.

**Upstream status**: not offered.

### 51 to 53. A MusicXML score plays each note, rest and gap for the ticks its file gives (tb.16)

The engine times a note or a rest by its written value (`@dur`, `@dots`,
or their `.ges`), the ratio of its innermost tuplet and its own
`@num`/`@numbase`; it never reads `@dur.ppq`, the ticks of the file.
Wherever the MusicXML importer wrote a value other than the ticks, the
score played otherwise than its file: on tb.15, 177 elements in 31 of
the 2,765 MusicXML scores of the corpus, so notes came early or late and
bars stretched. MuseNote grades a take by the same timing (its plan
V3_2_0_25, findings W17 to W20). Four causes, all in the importer:

- **A tuplet kept notes after its end (51).** `ReadMusicXmlBeamsAndTuplets`
  nested a beam and a tuplet that start on one note by the first beam-1
  "end" of any voice, where the loop closes a beam only on an "end" with
  no "continue"; files that mark beam 1 "end" while beam 2 goes on put
  the beam inside the tuplet. Closing the tuplet then left that beam
  open, and every later note went into it, at the tuplet's ratio (Will
  You Still Love Me Tomorrow bar 71: four 32nds after a triplet of 16ths
  at 2/3, bar 72 a sixth of a beat early).
- **A gap of no binary length was written short (52).** `FillSpace` split
  a `<forward>` into spaces of power-of-two lengths in floating point and
  truncated each to whole ticks: a gap a third of a quarter long became a
  chain of spaces down to 1 and 0 ticks, and the voice ended short.
- **Notes timed by a ratio no bracket shows played their plain value
  (52).** A `<time-modification>` of 3 in 2 with no `<tuplet>` was
  written `dur="8"` and played a full eighth.
- **A rest or note whose type disagrees with its ticks played its type
  (53).** Whole rests that fill a bar of another length (each played four
  beats: Since I Don't Have You, in 6/8, gained a beat of silence at
  each), rests typed without their dot, and grace rests, which take no
  time in the file and played as eighths.

**The rule.** The import writes each note, rest and gap so that the
engine plays it for exactly the ticks the file gives, and so that the
page shows what plays; no object built today changes its place in the
order of construction, so no id moves.

- **51.** A beam and a tuplet that start on one note nest by where each
  really ends in the note's own voice (the beam's end by the loop's own
  rule, the tuplet's stop): both are built as before and attached in
  that order. A tuplet's stop comes after the note's own beam end, and
  closes what was opened inside it and goes on past it; a beam that does
  ends with the tuplet, and the next notes are beamed afresh, with a
  warning. The chord the note begins stays open: its other notes follow
  the stop, and its own last note closes it.
- **52.** A gap whose length times the ratio of its open tuplets is a sum
  of written values is written as those values, counted in whole ticks.
  A gap that is not, and a note, chord or rest timed by a
  `<time-modification>` that no open tuplet gives, go into a tuplet that
  shows neither bracket nor number (`bracket.visible="false"`,
  `num.visible="false"`): for a gap, r in the time of the largest power
  of two below r, r the odd part of its length's denominator, holding
  written values that add up exactly; for a note, its own ratio, and
  neighbours of one ratio share one. Inside an open tuplet the unseen
  one holds the whole ratio of the gap's time: the engine times a note
  by its innermost tuplet alone, as the importer's own nested tuplets
  take a note's whole time-modification. A walk after the import does
  it, before the signs of patch 50: the import's spaces are kept (their
  ids) and given their values, the surplus deleted, and what it adds
  takes ids after every object the import built.
- **53.** A rest that fills its whole bar (no slash, no tuplet, no
  time-modification, not in a chord, at the bar's start) becomes the
  bar's rest, `<mRest>`, where the importer's comment always said so; it
  is one object either way, and keeps its id. Otherwise a note, chord or
  rest whose ticks make a written value (long to 2048th, up to two dots)
  is written that value. A grace rest is built and then dropped (MEI has
  no rest that takes no time), with a warning. Notes in a tuplet, with a
  time-modification, or of a fingered tremolo are left to their ratio.

**Measured** (tool/parity, tb.15 against tb.16):

- 185 of 19,930 outputs differ, all of the 31 scores: the MEI in its
  three forms, the page, the timemap, and the MIDI of 30 of them (Let It
  Be's last rest is now three beats long, as its file says, and nothing
  sounds after it). Every other output is the same, the pitch maps of all
  2,785 scores among them; seeded ids are the same on a fresh thread
  (2,785 of 2,785).
- Every element's time against its ticks (each note, rest, chord and
  space of the 2,765 MusicXML exports, by the engine's own rule): 177
  differ in 31 scores on tb.15, none on tb.16.
- Layers longer than their bar: 181 bars on tb.15, 146 on tb.16, none
  new. Every element of those 146 bars carries its file's ticks and plays
  exactly them: the files overfill them.
- Ids: every note of tb.15's export keeps its id, in order, and every
  other id is kept, but 39 surplus spaces of inexact gaps and 3 grace
  rests; 33 rests become bar rests with their id. Nested tuplets: 11 in 4
  scores on tb.15 (the fault of patch 51), none on tb.16.
- By patch: 51 changes 7 scores (each tuplet holds only its bracket's
  notes), 52 changes 9 (50 spaces given their values, 39 gone, 31 unseen
  tuplets), 53 changes 16 (33 bar rests, 9 values written as they play,
  3 grace rests gone); one score is changed by 52 and 53.
- Load and MEI export of the corpus's ten largest files, best of three:
  0.100 to 0.199 s against 0.102 to 0.198 s.
- `tool/log_format_audit.py`: 0 calls.

**Found by the gate**, and mended before the tag (a2aed60): a tuplet
whose stop is on the first note of a chord closed that chord with it, and
its other notes were lost (Como la Flor 5, Va Pensiero 5, El dia que me
quieras 1, The Blue Side of Lonesome 1) or began a chord of their own (in
We Are the World every later id moved); a beam that ends with its tuplet
was closed by the tuplet, and the beam end then ended a beam span opened
elsewhere on the staff (All By Myself, bars 39 to 40); an unseen tuplet
inside an open one took only its own ratio (no score of the corpus has
one).

**Cases**: `test/native/test_tb16_timing_engine.cpp` in MuseNote's
`corelib/verovio` (16, a small MusicXML score each, timed by the
timemap's fractions; 10 give another result on tb.15, 6 must not change
and do not); 13 deliberate breaks of the patches, each caught.

**Upstream status**: not offered.

### 54. Every tuplet is timed and read as its file says, nested ones by MEI's rule (tb.17)

MEI's rule for a tuplet inside a tuplet is that the ratios multiply. The
engine timed a note by its innermost tuplet alone
(`LayerElement::GetAlignmentDuration`): an MEI file written to MEI's
rule, and a MusicXML file that writes each level's own numbers
(`<tuplet-actual>`), played a triplet inside a triplet 3 in 2 where it is
9 in 4 (bar 2 of the probe at beat 13/3). The MusicXML importer made up
for it where a file gave only `<time-modification>`: the inner tuplet
took the whole ratio, so the page showed "9" and the MEI meant another
length to a reader that follows MEI. MuseNote's plan V3_2_0_26 (W21,
the owner's choice of 2026-11-12: MEI's rule everywhere), with what the
survey of the tuplet paths found beside it (W22, W25).

- **Timing.** The ratios of every tuplet around an element multiply. One
  tuplet gives its ratio as before.
- **MusicXML levels.** A tuplet takes its own level's ratio: the numbers
  its notation writes, else the time-modification of the note it times
  over the levels open around it. Every `<tuplet type="start">` of a note
  opens a level, outer first (the one that stops later; an outer level
  with no numbers is timed by the first note it holds directly, and is 1
  in 1 with no number shown when it holds none); every stop closes its
  level by `number`, inner first, and a chord's later notes do not give a
  stop again. One start and one stop a note were read: two stops on a
  note left the outer level open over the notes after it (a half note at
  2/3, bar 2 at beat 10/3), and of two starts the outer bracket was lost.
  Patch 51's nesting of a beam and a tuplet takes the innermost level's
  own stop; patch 52's gaps and unbracketed notes follow the rule inside
  open levels (a time-modified note whose ratio is not the product of the
  open levels gets an unseen tuplet of what is left over).
- **ABC.** A tuplet takes the next notes ABC gives it, r of `(p:q:r` (p
  was used: `(3:2:2` took a third note), wherever their beams begin and
  end. Only a beamed group of exactly its notes stayed in a tuplet: a
  triplet of quarters was no tuplet at all, a tuplet whose notes were in
  two groups was deleted, with notes it already held, and one that ended
  inside a group took the whole group. A rest and a space count; what
  takes no time before its first note (a change of clef) stands before
  it; a bar line or the next tuplet closes one that still waits, with a
  warning. `(5`, `(7` and `(9` are in 3 in a compound meter (6/8, 9/8,
  12/8) and in 2 otherwise, as ABC 2.1 has it (9 was always in 3, 5 and 7
  always in 2).

Not changed: the Humdrum export (`Tool_mei2hum::parseTuplet` already
multiplies), the Humdrum and PAE readers (they never nest), the MIDI
tremolo's stroke count (no timing ratio).

**Measured** (tool/parity, tb.16 against tb.17):

- 13 of 19,930 outputs differ, all MEI exports of ABC files of the
  parity set: `tuplets.abc` and 12 of MuseNote's own ABC exports. tb.17
  builds each of the 180 tuplets those files write; tb.16 built 130, and
  dropped notes with some of the others (Star Wars: 93 notes, now 101).
  Their generated ids move, as ABC ids are made in the order of building.
- Every other output is byte-identical: all MusicXML, MEI, Humdrum, PAE
  and GABC scores, in every form. No score of the corpus has a nested
  tuplet or a note with two tuplet notations.
- Seeded ids are the same on a fresh thread (2,785 of 2,785). MuseSync's
  24 starter songs: 120 outputs, none differs.

**Cases**: `test/native/test_tb17_tuplets_engine.cpp` in MuseNote's
`corelib/verovio` (19: nested MEI, nested MusicXML with and without level
numbers, two starts and two stops on a note, a chord that repeats a stop,
a gap and an unbracketed level inside nested ones, six ABC cases; 14 give
another result on tb.16, counting one subcase of tb.10's clef case that
pinned "the tuplet is dropped" and now says it holds its note; 5 must not
change and do not). 13 deliberate breaks, each caught.

**Upstream status**: not offered.

### 55. What a reader asks of the engine, in place of editing its file (tb.18)

MuseNote's reader loaded a score, took the engine's MEI, cut the part
names out of it (it draws them itself, over the page) and wrote a MIDI
channel for each staff into it, and loaded that text a second time:
1,528 of the corpus's 2,765 MusicXML scores were loaded twice for the
names alone, 250 to 360 ms more per open on a phone. MuseNote's plan
V3_2_0_27 (W11, W12): the reader asks the engine for both.

- **`staffLabelsHidden`** (off by default): `View::DrawLabels` draws
  nothing and keeps no width, for a staff, a staff group or a layer. The
  page is the one a score with no names gives; the MEI keeps the names.
- **`midiStaffChannels`** (empty by default): a list of "staff:channel".
  `Doc::ExportMIDI` plays a listed staff on that channel in place of its
  instrDef's (0 to 15; an entry that is no staff and channel is passed
  over). Set after a load, it is what the next MIDI is written with.
- **A text keeps its own spaces through MEI.** `MEIInput::LeftTrim` and
  `RightTrim` took all white space off the start of an element's first
  text and the end of its last. That is the file's layout only when the
  run holds a line break; a space on one line is text. A `<rend>` that
  began with a space after another run lost it when a score went out to
  MEI and came back ("Ø CODA" drawn "ØCODA"; 469 scores of the corpus
  changed text on a second load).

**Measured** (tool/parity, tb.17 against tb.18, both options off):

- 92 of 19,930 outputs differ, all MIDI files: the spaces of 3,673 lyric
  texts and one track name, and nothing else in them. The MIDI is written
  from the document read back from its own MEI, which now keeps the
  spaces the file has. Every page, MEI export, timemap and pitch map is
  byte-identical; seeded ids are the same on a fresh thread (2,785 of
  2,785).

**Cases**: `test/native/test_tb18_one_load_engine.cpp` in MuseNote's
`corelib/verovio` (3 cases, 9 subcases); 6 deliberate breaks, each caught.

**tb.19, the same day** (bc4c9fe): MuseNote's check of its reader on the
corpus found that `midiStaffChannels` set after a timemap or a MIDI had
been written did nothing: the MIDI is written from a document made at the
first of them, with the options of that moment. `Toolkit::RenderToMIDI`
and `RenderToMIDIFile` pass the channels on to it each time. One more
subcase (it fails on tb.18); no output of the parity set changes.

**Upstream status**: not offered.

### 397. Nothing is divided by a number of the file that is 0 (tb.83)

MuseNote plan V3_3_0_19 (root cause RC653, finding W659). Ours.

- **The cause.** What the engine divides by came from the file in six places, and nothing asked whether it is 0: a
  meter over 0 in a group of meters (`MeterSigGrp::GetSimplifiedMeterSig()` and both MusicXML readers), a hairpin
  from or to nothing whose ends meet on the page, a chord that says it has no dots, holds a dotted note and has a
  tie, a fraction over 0 in two of the built-in Humdrum tools (`meter` and `binroll`), and an EsAC tune's meter. An
  ARM processor answers 0 and goes on. An Intel one ends the process, and Android's engine is built for both
  (`x86_64`: many Chromebooks).
- **The standard.** C++, [expr.mul]: a whole number divided by 0 has no defined result. MusicXML 4.0 (`<beat-type>`)
  and MEI 5.1 (`meterSig@unit`) set the lower number no limit, so a file that says 0 is read, not refused.
- **The fix.** A meter over 0 in a group has its upper number drawn, as one that stands alone, and nothing is counted
  by it: the group's meter is that of its others. A hairpin of no length and a chord of no dots move nothing, an
  infinite value in a Humdrum tool has no whole part, and an EsAC tune over 0 is one whose meter is not told. The
  frozen 6.2.0 reader (`iomusxml620.cpp`, by patch 129's rule) gives 0 there, as its division did on ARM and as patch
  142 has it.
- **What it changes.** None of the 4,144 files has such a number. A user's file that has one opens on an Intel-type
  Android device too, where it closed the app.

### 396. The offset of a mark is its time in a file of MuseScore (tb.83)

MuseNote plan V3_3_0_19 (root cause RC646, finding W642), on patch 265 (RC385). Ours.

- **The cause.** MuseScore writes a mark that stands between two notes at the note before it, or at the bar's end,
  with the time between them as an `<offset>` that does not say whether it sounds. Since patch 265 such an offset
  moved what is drawn alone, in every file, and the tempo or dynamic played from the place where it is written.
- **The standard.** MusicXML 4.0, `<offset>`: it moves how a direction looks, and what is played only with
  `sound="yes"`. MuseScore's writer gives each mark's own time and never says that word, and its reader adds the
  offset to the time of every mark (3.6.2 and 4.6.0).
- **The fix.** In a file whose `<software>` is MuseScore, an offset that does not say whether it sounds is a time. It
  is one within its bar alone: MuseScore's marks stand in the bar that they are written in, and an offset that leads
  out of it (0.9.4 and 1.3 wrote some) is as the standard has it. So is every other program's, and one that says
  `yes` or `no` is what it says.
- **What it changes.** In five Catalog pieces, as their files were until 2026-12-24, 25 tempos play at their time
  again, as in the app of the stores (the files since then say it themselves), and 2 dynamics have it. No page
  changes, and no song sounds otherwise.

### 393. A reference is followed only to what it can lead to (tb.83)

MuseNote plan V3_3_0_19 (root cause RC627, finding W615). Ours.

- **The cause.** An element of MEI names others by their ids, and a file can name any element there, or one that is
  not there. Five references were followed without asking, and each ended the process: the list of a `<beamSpan>`,
  where a clef, a syllable, a tremolo or a tuplet was asked for a note's length; `@sameas`, where a note that is the
  same as its bar or its chord was played as that, and a sign that is the same as its note was played for ever; the
  start of a mark at a tremolo of two notes or a grace group, which have no time of their own; the start of a
  `<reh>`, where there is none; and `@next`, which was taken for the end of any mark that has none: a slur, a tie, a
  hairpin or a bracket was laid out by an end it did not have, and a next that is a note, a bar or a mark that begins
  nowhere was asked for its start. Other marks at such a group stood at the left of their bar, and a Humdrum copy
  left them out, or wrote the end of a slur alone. And a chord that a beam names by one of its notes kept its flag
  beside the beam. An element with a `@sameas` is not drawn, and what stands in it has no box: a beam over such a
  rest, and a tremolo at such a note with a dot, were set out by numbers that nobody had set. An empty `xml:id` was
  taken for an id: in the copy of a passage that is played again, each reference that is not there led to the element
  without a name, and its notes were silent the second time, or the process ended.
- **The standard.** MEI 5.1: `@plist` names what takes part, and a `<beamSpan>` goes from one event to another;
  `@sameas` names the element that this one is the same as; `@startid` and `@endid` name the first and the last
  element of the events that a mark applies to; `@next` points to the next one of what belongs together, and a
  hairpin, a slur or an octave line still has to say its own end (one of `@dur`, `@dur.ges`, `@endid` and
  `@tstamp2`). W3C, xml:id: an id is a name, of one character or more; MusicXML's `id` is the same (xs:ID).
- **The fix.** A `<beamSpan>` has the events that a `<beam>` would have, each once: the notes of a group for the
  group, a chord for its notes. Only something of a voice is the same as something of a voice: any other link leads
  to nothing, as one to an element that is not there, and the warning stays. A mark at a tremolo of two notes or a
  grace group begins at its first event and ends at its last, on the page, in the sound and in a Humdrum copy. A
  `<reh>` without a start hides no bar number. A direction, a dynamic, an octave line and a pitch bend that have no
  end are drawn on to where their next begins, as before; any other mark needs an end of its own, as without a next,
  and a next that begins nowhere is none. An empty id is no id, whatever the format: the element keeps the one that
  the engine gave it. What was not drawn is in the way of nothing, and a tuplet that is not drawn has no bracket to
  make room for or to move (two assertions ended a debug build there).
- **What it changes.** No page of a song or a Catalog piece changes; a user's MEI file with such a reference opens,
  where the app was closed.

### 392. Each note of a repeat is named after the note that it repeats (tb.83)

MuseNote plan V3_3_0_19 (root cause RC626, finding W614). Ours.

- **The cause.** A passage that is played again is copied, and each element of the copy is named after the one it
  copies. The names came from two lists, all elements of the passage and all of the copy, paired by their place. A
  remark (`<annot>`), a block of text (`<div>`) and a page header get no copy, so after one of them each note had the
  name of the next: the time map gave other notes for the second time through, a tie or a slur of the repeat joined
  other notes, and a `<beamSpan>` that took a tremolo for a note so ended the process.
- **The standard.** MEI 5.1, `<expansion>`: it names the sections that are played, in their order; what is played
  again is the same music.
- **The fix.** An element and its copy are named together, child by child, past what has no copy. (An element of a
  class without a copy is left out by design: the assertion that there is none, which ended a debug build, is gone.)
- **What it changes.** No song or Catalog piece holds one of these in a repeat. In a user's MEI file that does, the
  right notes light up and are held the second time.

### 391. A roll that is not drawn moves nothing (tb.83)

MuseNote plan V3_3_0_19 (root cause RC625, finding W613). Ours.

- **The cause.** A staff that is hidden in every bar of a line is taken out of the line, and the roll of a chord on
  it is not drawn. What keeps a roll clear of the notes before it asked for the roll's place all the same. There is
  none, and the process ended.
- **The standard.** MusicXML 4.0, `<staff-details>`: `print-object` says whether a staff is shown; MEI 5.1,
  `@visible`: the same.
- **The fix.** A roll that has no place moves nothing.
- **What it changes.** None of the 4,144 files hides a staff; a user's file that hides one under a rolled chord
  opens, where the app was closed.

### 390. A file whose bars do not begin together is refused, and the process goes on (tb.83)

MuseNote plan V3_3_0_19 (root cause RC624, finding W612). Ours.

- **The cause.** In MusicXML the bars of one part may begin where those of the others do not (`<measure
  non-controlling="yes">`). The reader does not read such music. It said so and then ended the process, and with it
  the app.
- **The standard.** MusicXML 4.0, `<measure>`: `non-controlling` is for music whose parts have bars of different
  lengths at one time. How a file that cannot be read is told of is the library's own rule: it is refused, with a
  message.
- **The fix.** The reader refuses the file with the message it had; so does the reader kept of 6.2.0. No other place
  of the engine ends the process by itself.
- **What it changes.** None of the 4,144 files has such a bar. A user's file that has one is still not opened, but
  the app stays open.

### 389. A figured bass is the staff's whose spine stands before it (tb.83)

MuseNote plan V3_3_0_19 (root cause RC622, finding W609). Ours.

- **The cause.** Which staff a `**fb` column belongs to was counted at six places in four ways: all spines of notes,
  with the hidden and the resting ones that have no staff on the page; all fields of a line, a split spine twice; the
  spines named `**kern` alone; or from the other end. The place could lie past the end of the list, or, for a resting
  staff that splits, before its start: the process ended, or the file was refused. And with the staves written from
  the top down, the brackets of the other staff's tuplets were turned away from the figures.
- **The standard.** Verovio's Humdrum documentation, "Figured bass": the figures are placed below the staff before
  them, and above it from `*above` on.
- **The fix.** The staff is looked up by its spine, where all else finds it. A figured bass before the first staff is
  that staff's. One beside a staff that is not on the page is not shown. A staff that rests has no voices there
  either, however its spine splits. The lists of what is told of a spine have a place for each spine, not a thousand.
- **What it changes.** No song or Catalog piece has a figured bass in Humdrum; a user's file that hides or splits a
  staff beside one opens.

### 388. What stands beside the staves of old notation goes with them into the new system (tb.83)

MuseNote plan V3_3_0_19 (root cause RC621, finding W608). Ours.

- **The cause.** A score in mensural notation or neumes is read as one endless bar, and its content is then moved
  into a system that can break anywhere, kind by kind. An editorial element around sections and a block of text were
  in no kind: they were deleted with the old system, while the editorial element's end was moved and asked for its
  start: the process ended. The text was only gone, from the page and from the saved score.
- **The standard.** MEI 5.1, `<section>`: it may hold annotations, readings, corrections and blocks of text beside
  its staves.
- **The fix.** All that stands in the system goes with it, in its order. The conversion to common notation, an option
  that the app does not use, has the same rule.
- **What it changes.** No song or Catalog piece is in old notation; a user's file with a remark in a section opens,
  where the app was closed.

### 387. The signs of each notation are counted for its own spines (tb.83)

MuseNote plan V3_3_0_19 (root cause RC620, finding W607). Ours.

- **The cause.** The signs before the notes are counted once for `**kern` and once for `**mens`. The second count
  went through the `**kern` notes too, which have no place in its table: it read and wrote before the table's start,
  which gave wrong signs or ended the process.
- **The standard.** Humdrum User's Guide, ch. 5: each spine has the representation that its exclusive interpretation
  names, and a file may mix them.
- **The fix.** Each count goes through the spines that it was asked for.
- **What it changes.** No song or Catalog piece has both; a user's file that has them opens with its own signs.

### 386. A stem starts at a head that is drawn with lines, or whose number the font has not (tb.83)

MuseNote plan V3_3_0_19 (root cause RC619, finding W606). Ours.

- **The cause.** Where a stem meets its head was asked of the head's sign. A note longer than a semibreve of old
  notation has none, it is drawn with lines, and neither has a head given by a number that the music font lacks: the
  process ended when the page was drawn. A note of nine flags (a 2048th) has none for them, and neither has a double
  sharp or flat with an arrow over a trill, a mordent or a turn: each ended the process too. And a note of old
  notation never got its stem, which a beam and a tremolo ask of every note in them.
- **The standard.** MEI 5.1, data.DURATION: a note, also one of a chord, may have any value up to maxima, and those
  of mensural notation; data.HEADSHAPE: a head may be given by its number. MusicXML 4.0, `<type>`: up to maxima;
  accidental-value: `double-sharp-up` and the three like it. SMuFL has flags up to the 1024th.
- **The fix.** Without a sign the stem starts at the head's usual place. A number that the font lacks gives the plain
  head, as it does for every other sign. No sign has no size, wherever one is asked for. The note's stem is told
  before the notes of old notation are left for having no flag.
- **What it changes.** None of the 4,144 files has such a note; a user's file that has one opens, where the app was
  closed.

### 385. What a tool leaves is read again before anything goes on with it (tb.83)

MuseNote plan V3_3_0_19 (root cause RC618, finding W605), on patches 229 (RC330) and 372 (RC541). Ours.

- **The cause.** A Humdrum file can start one of about ninety tools (`!!!filter: recip`). A tool that changes the
  score where it stands left the fields it added without a track, a place and a length, and the next tool or the
  reader went on with them: `recip`, `metlev` and `phrase` never ended, `deg` ended the process. A tool that was not
  given the value of an option (`recip -k`, without the number) was run all the same, and left the score half done:
  nobody read that again, and the reader never ended on it (`recip`, `metlev`, `phrase`, `imitation`, `fb`). What was
  held against one text was held against the next, and `kernify`, which gives a movement without staves its own, gave
  the second movement the text of both. Two tools wrote a text that is wrong in itself: `recip` joined the parts of
  two spines on one line and took a spine's number for its place on it, and a `**recip` column had no length, so that
  all notes beside one came late, in a typed file too. And tools asked their own lists for places that they have not:
  an option's name of 1,024 letters, a bar line without a number, a bar, line, staff or label that the score has not,
  a staff or a note in a text that has none, on a line a staff that begins later or has ended (`sab2gs`, `satb2gs`,
  `deg -I`), the fields of a line that holds a remark. An analysis that ended early left lists that point at fields
  which are gone, and what `extract -t` and `myank` had found in a text was read when that text was gone. And the
  reader itself had room for the beams, slurs and phrases of eight voices of a staff and four levels of `&`, and
  called itself for every empty line under a held note. A staff whose spine begins later (`*+`) had its place in the
  score looked for past its own end where nothing beside it has a rhythm, a text column for one: that ended the
  process, of a file without a tool too. The bars before such a staff were left out where it is the top one.
- **The standard.** Humdrum User's Guide, ch. 3: the output of one command is the input of the next, so each reads a
  text; ch. 5: neighbouring `*v` on one line are one join, and `*+` adds a spine at any place in the score.
  POSIX.1-2017, 12.2, guidelines 10 and 13: `--` ends the options, and `-` is an operand.
- **The fix.** What a tool changed in place is written and read again, without the rhythm, as the reader reads a
  file. A tool whose options cannot be read is not run, as humlib's own programs end then, and the score is read as
  it stands. A text that cannot be read ends the pipeline; it is said, and left out, after the tools as before them.
  Each movement has a `kernify` of its own, and keeps its name. `recip` writes two joins on two lines, and `**recip`
  has a length, as `hasRhythm()` says of it. Every option of the 83 tools that the filter runs was tried, each on its
  own, over odd scores on a memory-checked engine, and each place that asked past the end of a list asks first. The
  lists of open beams, slurs and phrases are as long as the staff has voices and levels. The class that searches a
  text (`HumRegex`) keeps it, since what it finds points into it. A spine that begins later goes on where the music
  before it stands, or begins it; the bars begin with the staff that begins first; and what the header has of a staff
  is no change where its spine begins. `recip` says that it can add nothing beside spines that change places or begin
  later.
- **What it changes.** No song or Catalog piece starts a tool. A user's Humdrum file that does so opens, where the
  app was closed or never came back; one with a `**recip` column plays in time, and one whose staff joins later has
  all its bars.

### 384. A group of meters with no meter in it gives none (tb.83)

MuseNote plan V3_3_0_19 (root cause RC615, finding W602). Ours.

- **The cause.** A `<meterSigGrp>` was asked for its first meter, or its next, also where it holds none: the process
  ended as soon as the score was read.
- **The standard.** MEI 5.1, `<meterSigGrp>`: it holds two meters or more, which may be groups themselves. This
  reader leaves a group in a group out, so a file that is valid can leave one empty.
- **The fix.** Such a group gives no meter, as one with `func="mixed"` gave none already, and the meter before it
  goes on. Each that asks was ready for that.
- **What it changes.** None of the Catalog's MEI pieces has one; a user's file that has it opens, where the app was
  closed.

### 383. What the file's first part changes stands at its own bar (tb.83)

MuseNote plan V3_3_0_19 (root cause RC614, finding W601), on patch 150 (RC127). Ours.

- **The cause.** The parts are read in the order of the `<part-list>`, and the keys, meters, breaks and tunings that
  are the whole score's are those of the file's first `<part>`. Where that one is listed later, every bar was there
  already when it was read, and all it changes went after the last bar, into one `<scoreDef>`. Patch 150, which hands
  a bar's change to its staves, took one bar's sign for another's there and ended the process. And where the first
  `<part>` has no id or is not listed it is not read at all, and a change of all the other staves was lost.
- **The standard.** MusicXML 4.0: a `<part>` is tied to its `<score-part>` by its id, and the list gives the parts'
  order from top to bottom, so the two may stand in different orders; `<attributes>` change the music from the place
  in the score where they stand.
- **The fix.** Each change and each break stands before the bar of the score that its measure is read for. No note,
  chord or rest has another id: the one `<scoreDef>` that 6.2.0 made takes its own as before, and any other stands
  beside the sequence. Where the file's first `<part>` is not read, a change of all staves is written from theirs,
  when every note has its id.
- **What it changes.** One song's page: A House Is Not A Home shows its four changes of meter. A user's file of that
  kind opens, where the app was closed.

### 382. A number that no score can have is held to the range it can have (tb.83)

MuseNote plan V3_3_0_19 (root cause RC613, finding W600). Ours.

- **The cause.** A rest of -4 bars, a staff of size 0 and a note in octave 99999 were taken as they stand, and what
  is drawn, played or copied goes on by them: the rest's signs and the dots of a repeat without end, each of fifty
  thousand ledger lines, two thousand million bars of time, a minute for a part of 32767 staves, and 2.4 GB for the
  Humdrum copy of a verse numbered 99999. A MusicXML bar had as many blank pages before it (`<print blank-page>`),
  and as many slashes in it, one for each beat, as the file says: two thousand million of either filled the memory.
  And a staff plays in the MIDI track that has its number: one numbered two thousand million, or a track of -1,
  filled the memory or ended the process.
- **The standard.** MusicXML 4.0 and MEI 5.1: the bars of a rest are a positive integer, an octave is 0 to 9; in
  MusicXML a string is numbered from 1, `blank-page` is a positive integer, and a `<staff-size>` is not negative; in
  MEI `@midi.track` is a positive integer. A Standard MIDI File counts its tracks in 16 bits. Neither format says how
  large a staff may be, nor how many a part may have: MuseScore's own range for the size is 10% to 1000%, and it
  takes 4 staves of a part.
- **The fix.** Each has its range at the one place that every format goes through: `MultiRest::GetBars()` is 1 or
  more, and so are the bars that the Humdrum writer reads for itself; `StaffDef::GetStaffSize()`, asked in the nine
  places that took the raw number, is 10 to 1000, and 100 where the file's size is none; nothing stands further from
  its staff than `LOC_LIMIT`, 100 steps, more than those octaves reach in any clef; a part has 100 staves at the most
  and a Humdrum copy 100 verses; a bar has `COUNT_LIMIT`, 10,000, blank pages before it and slashes in it at the
  most, in the frozen 6.2.0 reader too (`iomusxml620.cpp`, by patch 129's rule); a staff or an instrument whose
  number no track can have plays in the next free track. A MusicXML bar whose `<multiple-rest>` says less than 1 is
  read as any other, as MuseScore reads it.
- **What it changes.** None of the 4,144 files has such a number; a user's file that has one opens, where the app
  never came back.

### 381. The end of a principal voice that never began ends nothing (tb.83)

MuseNote plan V3_3_0_19 (root cause RC611, finding W597). Ours.

- **The cause.** A `<principal-voice type="stop">` closes the first bracket that is open, and took it from an empty
  list where none is: the process ended.
- **The standard.** MusicXML 4.0, `<principal-voice>`: it is a start or a stop, and nothing is said of one without
  the other.
- **The fix.** It asks first whether one is open, as a `<bracket>`'s end does, and the log names the measure.
- **What it changes.** None of the 4,144 files has a principal voice; a user's file that has only its end opens,
  where the app was closed.

### 380. The ratio of a tablature's notes goes around their group (tb.83)

MuseNote plan V3_3_0_19 (root cause RC597, finding W579), on patch 52. Ours.

- **The cause.** A ratio that no `<tuplet>` shows makes a hidden tuplet, and it went around the note inside its
  `<tabGrp>`: the group's own value was not shortened, and what followed came late.
- **The standard.** MEI 5.1 has no `<tuplet>` in a `<tabGrp>`: the group is what has the value. MusicXML 4.0,
  `<time-modification>`, is the note's, shown or not.
- **The fix.** Around the whole `<tabGrp>`, once, as around a chord.
- **What it changes.** None of the 4,144 files has a tablature; a user's guitar tablature keeps the time of its
  triplets.

### 379. A line break between two texts of one mark divides them (tb.83)

MuseNote plan V3_3_0_19 (root cause RC595, finding W578), on patch 89 (RC103). Ours.

- **The cause.** A line break at a text's end was taken for the file's layout, also where another text of the same
  mark follows, and both stood on one line.
- **The standard.** MusicXML 4.0: a `<direction-type>` is one mark, which may hold several `<words>`; the white space
  of a text is its own.
- **The fix.** It is layout only where the mark ends, and an `<lb/>` inside the first text's own `<rend>` where more
  of it follows.
- **What it changes.** The heading of Moonlight's first movement stands on two lines. It is the one mark of the 4,144
  files with such a break.

### 378. A syllable is held over bars and lines (tb.83)

MuseNote plan V3_3_0_19 (root cause RC589, finding W572), on patch 214 (RC295). Ours.

- **The cause.** A held syllable was kept for one line of words and one bar: a "|", the next line of words or the
  next line of music ended it.
- **The standard.** ABC 2.1, 5.1: "_" holds the syllable before it for one more note, "|" goes on to the next bar.
  Neither ends at a bar or a line, and abcjs and abcm2ps hold on over both. Where a bar has its words already, the
  "|" after them says no more than that.
- **The fix.** A "_" is kept with its note, by verse, and once the tune is read each voice's syllables are held over
  its notes: to the next syllable, or to the first note with neither, where the line ends. Words that have a bar for
  each bar of their music keep to it, as before: a "_" or a "*" past the end of its bar is not sung in the next, "|"
  does not go on from it, and the line is drawn to there.
- **What it changes.** No song; ABC files, and the app's own ABC copies opened again. A copy of MuseNote 3.1 or 3.2
  has a song's own underscores ("say __") as they are, and its words stand where they did.

### 377. The "b" and "#" of a chord symbol are signs (tb.83)

MuseNote plan V3_3_0_19 (root cause RC588, finding W570), with patch 337. Ours.

- **The cause.** A chord symbol kept the letters as typed, "Bb7", where one of MusicXML or MEI has the signs.
- **The standard.** ABC 2.1, 4.18: a note, its accidental ("b" or "#"), its kind and its bass; a program should not
  be strict about it. abcjs and abcm2ps print the signs.
- **The fix.** The signs of its note names, by the function that finds them for a transposition, and of its altered
  degrees (right before a number, not first in a word). A text that only begins as a name does ("About 120"), and an
  annotation, stay as typed.
- **What it changes.** No song; ABC files that users open.

### 376. A rolled chord is as fast as its shortest note needs (tb.83)

MuseNote plan V3_3_0_19 (root cause RC586, finding W566). Ours.

- **The cause.** The keys of a roll were struck one fixed step apart, also in a chord shorter than its roll: the last
  ones after they were let go.
- **The standard.** MEI 5.1, `<arpeg>`, and MusicXML 4.0, `<arpeggiate>`, give a roll no speed. MuseScore parts the
  chord's length among its notes, at most its own fixed step (`arpeggiorenderer.cpp`).
- **The fix.** The step is no longer than lets each key sound before it is let go. A note that a tie holds from
  before is not struck and needs none.
- **What it changes.** The Prelude in C minor (WTC 1), bar 34: one note.

### 375. An octave line stands over every voice of its staff, by the time of its notes (tb.83)

MuseNote plan V3_3_0_19 (root causes RC582, RC606, findings W562, W591). Ours.

- **The cause.** The MusicXML reader took for a line's notes those written between its start and its stop, and a file
  writes the voices of a bar one after the other: a second voice stood under the line or not by chance. The player
  and the Humdrum converter moved one voice of the staff. And a note whose head is not drawn kept its ledger lines,
  which patch 375 alone would have shown in one more bar.
- **The standard.** MusicXML 4.0, `<octave-shift>`, and start-stop-continue: start and stop are said in the order of
  the score, not in that of the file; number-level tells apart what overlaps in the file, so two lines of one number
  may overlap in the score, one in each voice. MEI 5.1, `<octave>`: its @staff, and a @layer where it names one.
  MuseScore's reader goes by the staff and the time (`importmusicxmlpass1.cpp`), and it writes a hidden note as
  `<notehead>none</notehead>` and draws no ledger line for it.
- **The fix.** The lines are placed once their part is read, over what is drawn on their staff from their start to
  their stop, by time; a stop is for the line its number names, else for its own staff's. Where two lines are open at
  once, a line has the stop that the file has next for its number, and a note goes with its own voice's line, or with
  the last that the file starts before it. The player and the converter move every voice, or the one @layer names,
  and none under a line whose notes say themselves where they sound (@oct.ges). A head that is not drawn has no
  ledger line. The app keeps a user's mark by its note's written octave, so it knows the note at its place by the
  octave it had before too (`MeiNoteRecord.wasDescribedAs`).
- **What it changes.** La Campanella (113 notes), the Toccata (7) and Ballade No. 1 (2; and its stray ledger lines).
  A copy saved before keeps its notes where they are, and sounds right; its stray ledger lines go too.

### 374. Ties and grace notes agree (tb.83)

MuseNote plan V3_3_0_19 (root cause RC581, finding W561). Ours.

- **The cause.** A tie's length was read before the grace notes have times of their own: a note tied to a grace note
  was not struck at all, and a grace note held into its main note sounded one note late.
- **The standard.** MEI 5.1, data.GRACE: "unacc" takes its time from the note before, "acc" from the note after.
  MusicXML's `<tied>` holds a note to the end of the last one.
- **The fix.** One function places the grace notes, where three did, and the ties are read after it.
- **What it changes.** No song by itself; a user's file with such a tie.

### 373. A sign at a grace note is that note's (tb.83)

MuseNote plan V3_3_0_19 (root cause RC578, findings W552, W560). Ours.

- **The cause.** A ")" or a "-" inside the braces was given to the last main note before them, so a slur that ends on
  a grace note took the end of a later one; and ">" and "<" after grace notes were passed over.
- **The standard.** ABC 2.1, 4.11 and 4.12: slurs and ties belong to the note the sign stands at, and a broken rhythm
  takes no notice of grace notes.
- **The fix.** Inside the braces a sign is the event's before it, grace or not; a tie from a grace note goes to the
  next note of its pitch in the group, or to the main note after it; a broken rhythm looks past the braces.
- **What it changes.** No song; ABC files with grace notes.

### 372. A work of several movements is one copy of several segments (tb.83)

MuseNote plan V3_3_0_19 (root causes RC541, RC590, findings W509, W573). Ours.

- **The cause.** The converter wrote the first `<mdiv>` alone, and the reader read the first segment alone. A text
  that humlib cannot analyse was converted all the same, and a stream that begins with comments gave a score with no
  page: either ended the process.
- **The standard.** Humdrum Extras: several texts in one stream, each after a `!!!!SEGMENT:` line.
- **The fix.** Each movement is a segment, and each segment an `<mdiv>`. A text without spines, or that cannot be
  analysed, is left out before any tool goes over it, and a file with none is refused.
- **What it changes.** The quartet's copy has its four movements. A damaged Humdrum file is refused, where the app
  was closed.

### 371. A tie from one staff to another is kept, and a chain of ties lasts to its last note (tb.83)

MuseNote plan V3_3_0_19 (root cause RC540, finding W508), with patch 365. Ours.

- **The cause.** "[" and "]" are looked for in one spine, so a tie to the other hand was lost in the copy; and the
  player joined a chain only in the order its ties stand in, and added up the lengths of its notes.
- **The standard.** Verovio's Humdrum documentation, "Cross-staff tied notes": the link signifier before each mark
  ("N[", "N_", "N]") with `!!!RDF**kern: N = linked`.
- **The fix.** The converter writes the linked form, which the reader knows. The player joins ties in any order and
  holds a note to the end of the last one, over what stands between; a tie that goes back holds nothing.
- **What it changes.** The copies of two Catalog pieces (five notes), and the player's side of 365's seven notes.

### 370. A mark inside a rest of several bars stands at its own time (tb.83)

MuseNote plan V3_3_0_19 (root cause RC573, finding W544). Ours.

- **The cause.** The bars of such a rest are one measure on the page. The marks of the later ones were set at its
  start, their chord symbols left out, and a line that goes over the rest counted each of them. The Humdrum copy
  writes the rest out as its bars, and gave the first of them every mark.
- **The standard.** MusicXML 4.0, `<multiple-rest>`: it shows several bars as one; each bar is still written, with
  its marks.
- **The fix.** Each mark stands at its own time of the rest, in proportion, and so does what its `<offset>` says; a
  line counts the rest as the one measure it is. The rest's length is counted in fractions, so that no meter a file
  can say takes a mark out of it; and it is a full bar also where a bar is no whole number of the file's ticks. In
  the Humdrum copy each mark goes with the bar it stands in; the Humdrum reader joins the bars without one again, and
  takes what stands before the next barline for the next bar's.
- **What it changes.** Superstition, bar 35 (v1 and v2): "D.S. al Coda" at the rest's end, in its Humdrum copy too.

### 369. A rehearsal mark stands at its beat (tb.83)

MuseNote plan V3_3_0_19 (root cause RC572, finding W543). Ours.

- **The cause.** It was read with no time and stood at its bar's start, and the Humdrum copy said no time of one
  either.
- **The standard.** MusicXML 4.0: a `<direction>` stands at the place of the cursor. MEI 5.1, `<reh>` has @tstamp.
- **The fix.** It gets the time it is written at. The Humdrum copy writes it as the mark's `qo`, the quarter notes
  from the barline, which Verovio's Humdrum reader reads.
- **What it changes.** Mack The Knife, Josie, J'ai Deux Amours, Superstition and Baila Esta Cumbia.

### 368. A grace note with no value is an eighth (tb.83)

MuseNote plan V3_3_0_19 (root cause RC571, finding W542). Ours.

- **The cause.** MusicXML lets a note leave its `<type>` out. A grace note then had no value and was drawn as a head
  with no stem.
- **The standard.** MusicXML 4.0: `<type>` is optional, and a grace note has no `<duration>` to tell it from.
  MuseScore and this engine's ABC reader take an eighth.
- **The fix.** An eighth. The app knows a user's mark on such a note at its place by the description without a value
  too (`MeiNoteRecord.wasDescribedAs`).
- **What it changes.** I Believe I Can Fly, It Ends Tonight and Under the Bridge (v1 and v2 of each).

### 367. A sign inside a chord's brackets is the next note's (tb.83)

MuseNote plan V3_3_0_19 (root cause RC570, finding W541). Ours.

- **The cause.** One inside the brackets went on the chord, and its short form was not read there.
- **The standard.** ABC 2.1, 4.17: a decoration may be one note's of the chord, inside the brackets, or the whole
  chord's, before them.
- **The fix.** A finger or an ornament is its note's; an articulation, which stands on the stem all the notes share,
  and any other mark stay the chord's.
- **What it changes.** No song; an ABC file with finger numbers in its chords.

### 366. A tuplet given by its ends holds those notes alone (tb.83)

MuseNote plan V3_3_0_19 (root cause RC551, finding W521). Ours.

- **The cause.** A `<tupletSpan>` was made a tuplet around the outermost elements that hold its two ends, so a beam
  that holds one end went in whole.
- **The standard.** MEI 5.1, `<tupletSpan>`: from its @startid to its @endid.
- **The fix.** Where the beam holds more than the span, the tuplet goes into the beam.
- **What it changes.** 27 of the 409 tuplets of Beethoven's quartet.

### 365. A tie holds over the notes between its two (tb.83)

MuseNote plan V3_3_0_19 (root causes RC549, RC550, findings W519, W520), on patch 62 (W55). Ours.

- **The cause.** The reader joined neighbours alone, because some files write slurs as ties.
- **The standard.** MusicXML 4.0, `<tie>` and `<tied>`: a start on the first note and a stop on the second of one
  pitch, with nothing said of what its voice plays between them.
- **The fix.** At the bar's end a stop left over also ends the start left over of its pitch, over notes alone: no
  rest between, and no start between that has no stop (the sign of a slur written as ties). The player's half is
  patch 371.
- **What it changes.** Arabesque No. 1 (bar 26) and the Prelude in C minor (bars 34 and 38): seven held notes are not
  struck again.

### 364. A note's sound is its pitch's (tb.83)

MuseNote plan V3_3_0_19 (root cause RC547, finding W517). Ours.

- **The cause.** A note with an `<accidental>` took its sound from the sign alone, so a word that is none of
  MusicXML's left it a natural.
- **The standard.** MusicXML 4.0: `<alter>` is the alteration that sounds, `<accidental>` the sign that is written.
  **kern holds the pitch that sounds.
- **The fix.** `<alter>` decides what sounds, and a sign the reader does not know is told from it. The Humdrum copy
  writes the pitch that sounds, up to three sharps or flats.
- **What it changes.** My Prayer v2 (live), bars 3 and 7: B double flat. Nobody's Perfect v1 (replaced), bar 73.

### 363. A chord's glissando is each note's own (tb.83)

MuseNote plan V3_3_0_19 (root cause RC546, finding W516). Ours.

- **The cause.** It was put on the chord's first child, which is a `<verse>` where the chord has words: no line was
  drawn.
- **The standard.** MusicXML 4.0: `<notations>`, and the `<glissando>` or `<slide>` in it, is a note's.
- **The fix.** Each note of the chord has the line its own `<notations>` say.
- **What it changes.** Help!, bar 43 (v1 and v2).

### 362. The signs a backslash makes are read in their order (tb.83)

MuseNote plan V3_3_0_19 (root cause RC533, finding W498). Ours.

- **The cause.** A line was cut at its first "%" of any kind, before the signs were read.
- **The standard.** ABC 2.1, 8.2: "\\", "\%" and "\&" are a backslash, a percent sign and an ampersand; \u has four
  digits.
- **The fix.** A comment begins at the first "%" that no backslash stands before; "\U" with eight digits is a code
  point too, and "\~n" in sung words is one letter.
- **What it changes.** No song; an ABC file with "100\%" keeps the rest of its line.

### 361. An octave clef with no side given has its 8 below (tb.83)

MuseNote plan V3_3_0_19 (root cause RC553, finding W523). Ours.

- **The cause.** A clef with @dis and no @dis.place was drawn with the 8 below, but its notes and its key signature
  were placed as under a clef without one.
- **The standard.** MEI 5.1 gives @dis.place no default. The usual clef with an 8 is the tenor's, below, and that is
  what the engine draws.
- **The fix.** Below, for the notes and the key signature too.
- **What it changes.** The Hymn to Joy's tenor (148 notes) stands an octave higher, in its place.

### 360. A clef is its staff's, for every voice (tb.83)

MuseNote plan V3_3_0_19 (root cause RC552, finding W522). Ours.

- **The cause.** A note was put at its height by the last clef of its own layer, which is another than the one drawn
  where a file has the change in one layer alone, or at another time in each.
- **The standard.** On paper a staff has one clef at a time. MEI 5.1: a `<clef>` in a layer changes the staff's clef;
  a copy of it in the other layers is a @sameas.
- **The fix.** Each note is read by the clef drawn last before it on its staff, grace notes too, and the next bar
  begins with the last clef in time.
- **What it changes.** The Mazurka op. 6/1, Scarlatti's sonata, the Toccata and the Pathétique's second movement; and
  copies saved before, which are right when they are opened (Clair de Lune, bars 66 to 69). With 359 and 361 no head
  shows another note than the one that sounds: 229 do with tb.82, in seven Catalog pieces.

### 359. A clef change stands at its time (tb.83)

MuseNote plan V3_3_0_19 (root causes RC543, RC545, RC558, findings W513, W515, W529), on patch 358. Ours.

- **The cause.** A clef's place in a voice is what the voice holds before it. Inside time that shows nothing the clef
  stood after that time, after a voice that ends early where the voice ends, and in an empty staff it was lost. A
  hidden dotted rest written anew for its ticks kept its dots.
- **The standard.** MusicXML 4.0, `<attributes>`: a change inside a bar counts in the order of the score, not in that
  of the file. MEI 5.1: a `<clef>` among a layer's events stands at the time of what precedes it.
- **The fix.** The unseen time ends at its clef: it is two, with the clef between them, or is added up to it. A rest
  written anew takes no dots with it.
- **What it changes.** La Campanella (bar 129 among them), Arabesque No. 1 and the Toccata.

### 358. A place in a bar is counted exactly, not in the file's rounded lengths (tb.83)

MuseNote plan V3_3_0_19 (root causes RC532, RC543, RC544, RC591, RC593, findings W497, W513, W514, W574, W576). Ours.

- **The cause.** Divisions round a length that is no whole number of them, and the MusicXML reader counted places in
  the rounded lengths while its notes last the exact ones: a later voice began up to 14 ticks late, and hair-thin
  gaps were filled. A clef change in a gap was lost or late; `<divisions>` of 0 with a gap never ended; a `<backup>`
  past the bar's beginning was followed; and a gap of an uncommon length in a Humdrum file lasted a quarter.
- **The standard.** MusicXML 4.0, `<divisions>`: a positive number of divisions per quarter note; a `<backup>` does
  not leave its bar. MuseScore takes such a one for the bar's beginning.
- **The fix.** The cursor is an exact fraction, beside the file's own count, which says only how many ids the spaces
  take (no note's id moves). Divisions of 0 or less, or past what a bar can be counted in, are told from the first
  note, as missing ones are. The Humdrum reader fills a gap of any length. A tuplet is asked for its first element
  where all of them were listed for each, which a gap of 8000 quarters made 9 s. A `<fret>` on a staff that is no
  tablature is read as before, and no longer ends a debug build.
- **What it changes.** Chord symbols, words, rests and clefs stand at their time in 19 files (live: Roxanne,
  Superstition v2 and Your Song v3).

### 357. A grace note's stroke and its time are two things (tb.83)

MuseNote plan V3_3_0_19 (root cause RC531, finding W496), on patch 104 (RC126). Ours.

- **The cause.** The stroke alone decided both, in the MusicXML reader and in the drawing.
- **The standard.** MusicXML 4.0, `<grace>`: slash is the stroke, steal-time-previous and steal-time-following say
  which note the time is taken from. MEI 5.1: @stem.mod is the stroke, @grace the time.
- **The fix.** Each is read, kept and drawn by itself. A user's mark on such a grace note was kept with the time its
  stroke told; the app knows the note at its place by that too (`MeiNoteRecord.wasDescribedAs`).
- **What it changes.** The strokes of the Mazurka op. 6/1, in the file it had until 2026-12-24. A MusicXML copy that
  says whose time is stolen, as the app's does from plan V3_3_0_16 on, plays its grace notes as the score: 178 in
  four pieces sounded on the beat.

### 356. A tie or fermata said twice is one (tb.83)

MuseNote plan V3_3_0_19 (root cause RC530, findings W495, W512). Ours.

- **The cause.** @tie and @fermata were each made an element whether or not the file had one: the mark was drawn and
  exported twice, and a chain of ties said twice was broken.
- **The standard.** MEI 5.1: the attributes and the elements are two ways to say one mark.
- **The fix.** An attribute that an element already says makes none.
- **What it changes.** In the files that eight Catalog pieces had until 2026-12-24, 564 ties and 57 fermatas are
  drawn once, and tied notes last to their end. The files that are live since then say each once.

### 355. A mark is moved to the bar of the note it starts at (tb.83)

MuseNote plan V3_3_0_19 (root cause RC554, finding W524). Ours.

- **The cause.** The engine draws, times and exports a mark from the bar it stands in, and only warned where its
  @startid is in another one: it found nothing to hold on to.
- **The standard.** MEI 5.1 guidelines, 4.2: a slur or tie is best given in the bar where it starts, and may stand in
  the one where it ends or in the last one.
- **The fix.** The reader puts each such mark into the bar its start is in.
- **What it changes.** Ein feste Burg has the two slurs that were missing and its six fermatas in place, and so has a
  page of the Musikalisches Opfer's trio, in the files these two had until 2026-12-24. The files that are live since
  then have each mark in its bar.

### 354. A score of several sections, or with an ending beside its section, has an order of play (tb.83)

MuseNote plan V3_3_0_19 (root cause RC529, finding W494), on patch 57. Ours.

- **The cause.** The order was made only for a score in one section with its endings inside it, so any other played
  its bars once, without the repeats its page prints.
- **The standard.** MEI 5.1 guidelines, 2.1.2.2: a `<score>` holds sections and endings side by side; that is its
  most common form.
- **The fix.** The one rule (`OrderOfPlayOf`) takes the bars of the whole piece, whatever holds them.
- **What it changes.** The Hymn to Joy, Beethoven's quartet, the Mazurka op. 6/1, Mozart's quintet and Scarlatti's
  sonata play their repeats, in the app and in their copies.

### 353. Of two tempos at one tick the last one holds (tb.83)

MuseNote plan V3_3_0_19 (root cause RC528, finding W493), on tb.80. Ours.

- **The cause.** The MIDI file kept the first tempo of a tick and the time map the last, so the sound and the cursor
  parted: a tempo at a bar's end, or one a hair before it that rounds to it, kept the next bar's own out of the MIDI
  file.
- **The standard.** Standard MIDI Files 1.0: a Set Tempo holds until the next one; at one tick the later one is the
  one that lasts.
- **The fix.** The last tempo of a tick holds in both.
- **What it changes.** Clair de Lune (ten bars at 18 beats a minute, up to 122 seconds apart), the Toccata (12 s) and
  Arabesque No. 1 (7 s) play as their cursor goes. The fault came with tb.80: no store version has it.

### 352. A roll over two staves is one roll (tb.83)

MuseNote plan V3_3_0_19 (root cause RC539, finding W507). Ours.

- **The cause.** The converter wrote ":" for every roll, and the reader takes "::" for one that crosses staves: one
  roll came back as one on each staff, and the reader dropped a second voice's roll where the staff before had one.
- **The standard.** **kern: ":" arpeggiates a chord in one spine, "::" across the system.
- **The fix.** "::" over two staves, ":" on one; a bracket that says not to roll (@order "nonarp") is no roll; the
  reader looks at its own staff's voices alone.
- **What it changes.** The copies of six Catalog pieces with such rolls.

### 351. The score alone is read, and all of it (tb.83)

MuseNote plan V3_3_0_19 (root causes RC522, RC585, RC592, findings W486, W565, W575). Ours.

- **The cause.** An incipit in the header (`<incip><score>`) gave the count of staves, and what stands straight in
  the `<score>`, an `<ending>` or a break, was passed over with its bars. A line break was written without the name
  of its group, which no reader takes, and a page break not at all; one before the first bar ended the process.
- **The standard.** MEI 5.1: the music is the `<mdiv>`'s `<score>`, which holds sections, endings and breaks alike.
  Verovio's Humdrum documentation: `!!LO:LB:g=original`, `!!LO:PB:g=original`.
- **The fix.** Only the piece's own score is read; an ending or a break straight in it as one in a section; breaks
  are written with their group, and one before the first bar gets a bar line to stand at.
- **What it changes.** Hilf, Herr Jesu's copy has all its voices (it had the soprano alone), the Hymn to Joy's its 24
  staves (it had one). Copies keep the score's line and page breaks.

### 350. A beam's tuplets of several ratios are each a tuplet (tb.83)

MuseNote plan V3_3_0_19 (root cause RC535, finding W503). Ours.

- **The cause.** The groups were compared while they were renumbered, a number already moved up with one that was
  not, so only the first change of ratio under a beam was seen.
- **The standard.** A tuplet is one ratio (MEI 5.1, `<tuplet>` num and numbase); **kern gives each note its own
  value.
- **The fix.** Each change of ratio begins a tuplet, and the numbers are made anew from the starts and ends.
- **What it changes.** La Campanella's copy from bar 75 on (10:8, 6:4 and 15:12 under one beam), and any Humdrum file
  with such a beam.

### 349. A line of interpretations has as many voices as the notes after it (tb.83)

MuseNote plan V3_3_0_19 (root cause RC534, finding W502), on patch 181. Ours.

- **The cause.** An octave line's or a pedal's line inside a bar had a field only for a voice it is held over. Where
  a voice's note ended there, voices that still sound were joined, and the copy's rhythm did not add up.
- **The standard.** Humdrum User's Guide, ch. 5: as many tokens as active spines.
- **The fix.** The line has as many voices as the notes that follow it, as patch 181 has it for tempos.
- **What it changes.** The copies of Liebestraum No. 3, Ballade No. 1 and La Campanella open again.

### 348. A beam that a tuplet's bracket crosses is one beam (tb.83)

MuseNote plan V3_3_0_19 (root cause RC505, findings W463, W478). Ours.

- **The cause.** In MEI a `<beam>` and a `<tuplet>` can only hold one another. Where one begins in the other and ends
  after it, the MusicXML, Humdrum and ABC readers cut the beam or let it run on (upstream's TODO). And where a beam
  goes on in the next line, it began before its first note there by half the mean distance of its notes, wherever
  that was: in the key, in the clef, or left of the page (upstream the same). It also had a part in the line of its
  start when none of its notes stood in that line.
- **The standard.** MEI 5.1, `<beamSpan>`: the other way to write a beam, above all one that a `<beam>` cannot hold.
  Its list names its notes, its start and end the first and the last of them. MusicXML's `<beam>` and `<tuplet>` know
  nothing of each other. In LilyPond a beam goes on after what its line begins with (`lily/beam.cc`), as every other
  mark does here.
- **The fix.** It is a `<beamSpan>` of exactly its notes, as a beam over a barline is. Two rules of a `<beam>` hold
  for it too: a grace note among its notes is no part of it, and a note stands in one beam. In every reader it takes
  no id of the sequence and leaves those of the beams its parts were, so that each note after it keeps its own
  (RC473). What goes on in the next line starts after its clef and key at the earliest. A beam has a part in the
  lines of its notes and in no other, and no note before its start's bar or after its end's.
- **What it changes.** Twinkle Variations (bar 281), three versions of Love Song, and Ballade No. 1 (bar 93: a grace
  note has its own stem and flag). In Every Breath You Take, How Deep Is Your Love, If You Leave Me Now and Killing
  Me Softly (all live), and in twenty of the 4,147 songs as MuseNote 3.2.0 saves them, a beam no longer runs into the
  key, the meter or the clef. The app's editor and copies read such a beam since the same plan.

### 347. A score's tuning is held once (tb.83)

MuseNote plan V3_3_0_19 (root cause RC507, finding W466), a port of upstream's 81b61cae5 and 0f719fd16 (6.4.0).

- **The cause.** Each `ScoreDef` held a `CustomTuning`, which reads the twelve tones of equal temperament from their
  text as it is made, and one is copied for every measure.
- **The standard.** Upstream's rework: a pointer, NULL where the score has no tuning of its own.
- **The fix.** The same shape, with a shared pointer in place of the bare one, which each place that copies has to
  clear and nobody frees.
- **What it changes.** The first page comes sooner: Fallin' in 32 % less time, Bohemian Rhapsody 41 %, Ballade No. 1
  19 %. A score with a tuning of its own plays as before.

### 346. A note under a clef with an 8 stands where the clef without it has it (tb.83)

MuseNote plan V3_3_0_19 (root cause RC496, finding W451). Ours.

- **The cause.** The engine takes a note's @oct as the octave that sounds and moves its head by the clef's @dis. The
  reader wrote the letter's octave there, so the head stood an octave from its place.
- **The standard.** ABC 2.1, 4.6: the 8 is drawn, and what is played is an octave higher or lower.
- **The fix.** The reader writes the octave that sounds, as the other readers do. The MEI reader mends a copy saved
  before: a note with an @oct.ges under such a clef was read so. The app keeps a user's mark by its note's octave, so
  it takes the letter's from the clef (`MeiNoteStructure.scan`, isAbcTune), and the marks on such a tune stay.
- **What it changes.** No song; a user's ABC tune with such a clef, and the app's own ABC copies opened again.

### 345. A two-note tremolo's own 2:1 is no tuplet (tb.83)

MuseNote plan V3_3_0_19 (root cause RC490, finding W444). Ours.

- **The cause.** MusicXML times the two notes of a tremolo by a ratio of 2:1, and MEI's `<fTrem>` does so by itself.
  The reader made a hidden tuplet of it inside the `<fTrem>`, which can hold none: the tremolo was silent, and what
  followed came early.
- **The standard.** MusicXML 4.0, `<tremolo>`: the notes of a double tremolo carry a time modification of 2 to 1,
  multiplied by a tuplet's own ratio where they stand in one.
- **The fix.** The 2:1 is left to the tremolo, and what the notes are timed by besides goes around the `<fTrem>`. The
  MEI reader mends a copy saved before. What a value lasts with its dots is counted in one place now (`WithDots`),
  not in four.
- **What it changes.** No song has such a tremolo; a user's file sounds, in time.

### 344. A time is the MIDI tick nearest to it (tb.83)

MuseNote plan V3_3_0_19 (root cause RC513, finding W417). Ours.

- **The cause.** A MIDI file counts whole ticks. A time that is one (a triplet's third note, 280 ticks) comes out of
  the doubles as 279.99999999999994, and was cut to 279.
- **The standard.** Standard MIDI Files 1.0: a delta time is a whole number of ticks. Of two, the nearer one is the
  note's own.
- **The fix.** The nearest tick, everywhere. A repeated beat is found by ticks against ticks, and events of one
  controller at one tick are sorted by their value.
- **What it changes.** 4,022 notes in 516 files began a tick early, and none does now. A mark placed by such a time
  finds its note (live: Agnus Dei, Oye Como Va v2, Radetzky-Marsch).

### 343. The names of split spines stay short (tb.83)

MuseNote plan V3_3_0_19 (root cause RC489, finding W443). Ours.

- **The cause.** Spines joined that are not the two halves of one split got their names one after the other, and each
  later split wrote that name twice: it doubled with each join and split, until the memory was gone.
- **The standard.** Humdrum User's Guide, ch. 5: any adjacent spines may join, and a joined one is one spine.
- **The fix.** A joined spine goes on under the first one's name, and a level of names at which nothing parts any
  more is dropped: a name has at most as many levels as its track has spines, less one. The halves of a split get
  their name back as before (the same names on 90,000 random lines).
- **What it changes.** The copies of Clair de Lune and Liebestraum No. 3, which never came to an end, and of the
  Moonlight, which took 3.2 GB, are made in at most 462 MB.

### 342. A staff that gains several voices at once has a field for each voice it had (tb.83)

MuseNote plan V3_3_0_19 (root cause RC501, finding W458). Ours.

- **The cause.** `HumGrid::manipulatorCheck` counted the fields of a line of manipulators right only where a staff
  grows by one voice.
- **The standard.** Humdrum User's Guide, ch. 5: each line has as many tokens as there are active spines.
- **The fix.** The last voice splits into all the new ones, and those before it go on.
- **What it changes.** The copies of the Toccata, Symphony No. 5, Ballade No. 1 and La Campanella have as many fields
  as they need (with 349 and 350 they open again).

### 341. A triangle in a chord symbol and an accidental among words are the music font's (tb.83)

MuseNote plan V3_3_0_19 (root cause RC510, findings W472, W473), on patch 340. Ours.

- **The cause.** No text font of the app has a triangle, so each phone drew its own; and the flat among words was the
  staff's, which hangs below the words' line.
- **The standard.** SMuFL 1.4: U+E873 is the major seventh's triangle, and U+ED60 to ED64 are the accidentals that
  stand on a text's line.
- **The fix.** Only what is drawn and measured changes: the score's text, and so every copy, stays as it is typed.
- **What it changes.** The triangle in 21 songs (128 places) and the flat among words in 4 files look the same on
  every phone now. So does a double sharp or flat that a chord symbol gets in another key (A♭Maj7 a semitone up is
  B𝄫Maj7): of 4,169 files 678 have one a semitone up, 91 three down.

### 340. SMuFL's signs for chord symbols and for text are switched on (tb.83)

MuseNote plan V3_3_0_19 (root cause RC510, findings W472, W473). Ours.

- **The cause.** The engine's list of signs (`fonts/supported.xml`) leaves out U+E870 to E874 and U+ED60 to ED64, so
  no text could use them, though the music font has them.
- **The standard.** SMuFL 1.4: the ranges for chord symbols (U+E870 to U+E87F) and for their accidentals (U+ED60 to
  U+ED6F).
- **The fix.** They are switched on as optional signs, which a default font need not have (Leipzig has none), and
  `fonts/generate.py` makes `smufl.h` and the fonts' data anew. The CSS files for web pages need fontforge and stay
  as they were.
- **What it changes.** Nothing by itself: patch 341 draws them. Both apps carry the new font data.

### 339. Chord symbols above the staff and below it are two rows (tb.83)

MuseNote plan V3_3_0_19 (root cause RC500, finding W467). Ours.

- **The cause.** All chord symbols of a staff were one group for their spacing (`preparedatafunctor.cpp`), so one
  above and one below at the same time pushed each other aside.
- **The standard.** MEI 5.1, `<harm>` place: above and below are two places; what stands in one takes no room in the
  other.
- **The fix.** A group for each side.
- **What it changes.** No song has symbols on both sides of a staff; a user's file may.

### 338. A chord symbol's steps and accidentals are printed as the file shows them (tb.83)

MuseNote plan V3_3_0_19 (root causes RC499, RC514, findings W457, W477). Ours.

- **The cause.** The reader took `root-step@text` but not `bass-step@text`, and printed an accidental the file hides
  (`print-object="no"`).
- **The standard.** MusicXML 4.0: the text of `<root-step>` and of `<bass-step>` is what the page shows for the step;
  `<root-alter>` and `<bass-alter>` have print-object and location.
- **The fix.** Both texts are read, a hidden accidental is left out, and each accidental stands on its own side of
  its step.
- **What it changes.** Two songs show "/D" where they showed "♭/D".

### 337. Every note name of a chord symbol moves with the key (tb.83)

MuseNote plan V3_3_0_19 (root causes RC498, RC499, findings W456, W457). Ours.

- **The cause.** `harm.cpp` looked for the root at the text's first character alone, and cut off what follows the
  bass. A chord in brackets ("(G/D)", the second of "G(Em)") kept its name in another key, and lost what stands after
  its bass.
- **The standard.** ABC 2.1, 4.18: a second chord may stand in brackets behind the first, and the bass may be any
  letter, small or capital. MusicXML 4.0 lets an accidental stand before its letter (`<root-alter>` location).
- **The fix.** The root (behind a bracket or a space too), the bass and those of a chord in brackets each move; all
  other text stays as it is.
- **What it changes.** 15 songs, 30 places, keep no chord of the old key any more. No page changes in a song's own
  key.

**Gate of tb.83** (tb.82 against tb.83, each with the app code and the font data it ships with; one run, 2026-12-25
11:14 to 15:31, scratch `gates83`, 90 steps; then the sources it found at fault mended and tested again, see below).
Native: the suite of the final sources, 1,194 cases, 328,497 assertions, all pass (sixteen older cases expect what this
round changes on purpose); the same under ASan and UBSan with its asserts on (1,192 cases, two about addresses are not
built there; in 96 parts, 328,464 assertions): no memory error, no wrong assert, and five number reports, each in a line
tb.82 has (four of numbers that a case gives as impossible on purpose, and RC651). Parity, 12,774 MEIs of the inputs
tb.82's gate had and more: 120 say something else, 71 pages and 6 time maps too, each on its patch's list; the MIDI of
511 differs, of 499 by one tick alone (344). 4,518 inputs read back from their MEI as they were. No empty attribute in
12,814 MEIs. Every corpus input under ASan and UBSan: no report, and no exit code other than the plain run's in 17,292.
Every page, MIDI file and time map of 4,083 song and Catalog files (5,319 pages) is as the list of the round says
(`expected.tsv`: 101 files, by cause): 150 pages in 90 files are drawn otherwise, 17 time maps are others. That step
draws one width, with staff labels. After it all 4,169 files were compared in the seven views the app has of a score
(without labels at 3000, 2100, 1400 and 1000, a semitone up, three down, and printed; 46,811 pages): beside the list,
three more songs have a beam that goes on in the next line start after the clef at another width (348), and a double
sharp or flat that a chord symbol gets in another key is the music font's (341: 678 files a semitone up, 91 three down).
Nothing else differs. Thirteen guards read all 4,059 song files and the 25 Catalog pieces in other formats, 0 wrong;
eight are new: `played_as_shown.py`, `heads_by_their_clef.py`, `marks_in_place.py`, `read_as_written.py`,
`octave_lines.py`, `notes_on_their_tick.py`, `chord_symbols_move.py`, `humdrum_copies.py`. The export gate on the corpus
(4,104 songs, the 1,979 live ones among them): no mark moved; it names one song more, Nobody's Perfect v1, a replaced
file whose note says that it sounds flat and prints a sharp (MuseNote W706). Leaks: every song (3,692) and every Humdrum
read-back (4,104), 0. The frozen readers' MEI: 194 ABC files the same, and 6 of 3,798 MusicXML files give a `<space>`
its `@dur="2048"` too. MuseSync's 24 starters: 3 play one tick otherwise (344), none is drawn otherwise. The render
history: 2 of 3,198 songs drawn otherwise, as listed (368); the reader's switch: 0 song-widths drawn otherwise than
loaded; the taps: 0 broken of 2,556. The engine says 11,048 messages for tb.82's 11,058.

**What the gate found in tb.83 itself, mended before the tag:** a `<beamSpan>` of the ABC reader took an id of the
sequence (348); two octave lines at once over one staff were added up (375); words after a word's own `__` stood a bar
late in a copy of MuseNote 3.1 or 3.2 (378); a rest of several bars that is no whole number of ticks was told a pickup
(370); a Humdrum score with one numbered bar, its last, was refused by `myank` (385); the part of a beam that goes on in
the next line began on the clef where notes of its first bar there have a beam of their own (348,
`BeamSpanSegment::AppendSpanningCoordinates`; three copies that MuseNote 3.2.0 had saved showed it, and four live songs'
beams stand clear of their key, meter or clef with it); and four assertions of a Debug build were wrong (358, 392, and
two for 393). After it every song, every one of the app's own copies as tb.82 and tb.83 write them (32,826 files), the
4,242 copies that MuseNote 3.2.0 saves of the songs and Catalog pieces, and 129,188 scores made by rule were compared
whole, tb.82 against tb.83, by kind of difference: each of the kinds is one the patches name. An engine with its asserts
on read, drew, played and saved the 4,144 files, those 32,826 copies, the 129,188 made scores and 69,191 more (every
value the schemas allow, every reference): none of the asserts is wrong for a file of ours, and five are for made
scores. tb.82 built with its asserts ends at the same five, and they are harmless in a release build (`iomusxml.cpp`, a
TAB clef on a staff without `<staff-details>`; `iohumdrum.cpp`, a `**deg` with an approach sign; `metersiggrp.cpp`, a
group without a known `@func`; `floatingobject.cpp`, a tie to a note that is not drawn; `alignfunctor.cpp`, neumes in
two `<staff>`s of one number with a `<divLine>` each, when the score is saved).

**What the last of these runs found** (2026-12-26, the 69,191 scores on the engine that checks its memory): a note has
one beam since 348, so the start of a `<beamSpan>` that stands in a `<beam>` is none of its notes. Where a line breaks
after it, the start's line kept a part of the beam without a note: that part was read one place before the list, and
the next line's beam was drawn in it too. A beam's lines are those of its notes now (`CalcSpanningBeamSpansFunctor`,
`BeamSpanSegment::SetSpanningType`), and none of its notes stands before its start's bar or after its end's, whatever
its list names (`PrepareBeamSpanElementsFunctor`). None of the 4,144 files has such a beam. Of the 4,147 songs' copies
seven have ten of them, and drawn at 22 widths they showed 48 parts without a note; tb.82 draws 34, in three copies.
Now there is none. After it both suites, every page, MIDI file and time map of the 4,144 files, the 4,242 copies and
the comparisons with tb.82 were run again on the final sources, and nothing else had changed. The 32,261 of those
scores that hold a `<beamSpan>` were read once more by the engine that checks its memory: none shows it, and one is an
old fault of a lute tablature without strings (MuseNote W731).

**MuseNote's own half.** The app keeps a mark by its note's place and its description. A note under a clef with an 8 is
described by the octave of its letter in an ABC tune, as before 346; a grace note is known by its earlier description
too (357, 368), and so is a note that 375 puts under or beside an octave line. The gate's own place check reads the
songs and not the Catalog's 40 MusicXML pieces, so it had passed over 84 such notes in three of these (La Campanella 75,
the Toccata 7, Ballade No. 1 2). Asked after it of the app's own resolver, with a mark on every note: each of the
743,788 on the 4,169 song and Catalog files, made on tb.82 or on tb.77 (MuseNote 3.2.0), is found on its note, and so is
each of 750,161 on our ABC copies; of those that MuseNote 2.1 to 3.0.1 kept (an id and nothing else) 136 in 14 files are
not, the same ones as on tb.82.

**Copies saved before tb.83** (AGENTS.md, "Saved copies"). The MEI that tb.77, the engine of MuseNote 3.2.0, writes of
4,147 inputs, and of 95 Catalog files (each piece as it stood before and after its corrections of 2026-12-24), was read
by tb.82 and by tb.83. No copy reads worse, so none needs a repair. Of the 4,147, 3,603 are the same and 483 play within
a tick (344); 29 draw the triangle in the music font (341), 25 a beam over a barline otherwise (348), and 7 hold a tied
note to its end (371, 374). Of the 95, 31 are the same and 32 play within a tick. The other 32 have what the MEI reader,
the layout and the player do for every score: five pieces play their repeats (354), a mark said twice is one and stands
in its bar (355, 356), a tuplet holds what its ends say (366), a head stands by the clef drawn last (360, 361), and the
stray ledger lines of Ballade No. 1 go (375). What another reader writes otherwise since (338, 348, 350, 352, 357 to
359, 362 to 365, 367 to 370, 372, 373, 375, 377 to 380, 383 and 396) does not reach a copy saved before: it holds what
the reader gave then. Two exceptions are mended where the copy is read: the 2:1 of a tremolo (345) and the octave of an
ABC tune under a clef with an 8 (346; a copy of MuseNote 2.1 to 3.0.1 says too little for that).

### 336. An arpeggio goes from pitch to pitch (tb.82)

MuseNote plan V3_3_0_18, found while patches 333 to 335 were checked over every song (root causes RC106, its second
place, and RC506; findings W464 and W465). Ours: upstream's develop has the same code.

- **The cause.** `Arpeg::GetNotes` gave an arpeggio's notes as a set in the order of their memory addresses, sorted
  afterwards by pitch alone. Where two voices hold one pitch, memory decided which of them is struck first, and which
  gives the sign its size. Each of them also took a step of its own, so one key was struck twice. And the player never
  asked whether the sign is the bracket that says not to arpeggiate.
- **The standard.** MEI 5, `<arpeg>`: a chord's notes are played one after another; `@order="nonarp"` is the bracket
  that says they are not, as MusicXML's `<non-arpeggiate>`. Two voices on one pitch are one key.
- **The fix.** The notes are named once each, in the arpeggio's own order, and sorted without changing it for equal
  pitches. The play goes on by a step only where the pitch changes. A `nonarp` moves no note, and a cue note that is
  not sounded (`midiNoCue`) takes no step.
- **What it changes.** 16 arpeggios in four pieces of the public Catalog: Mozart's Turkish March (6), Debussy's Clair
  de Lune (4), Liszt's Liebestraum No. 3 (4) and Bach's Prelude in C minor (2, where one line of the page moves too).
  No licensed song has two voices on one key of an arpeggio, and none has the bracket.

### 335. A clef change is placed by its own bar (tb.82)

MuseNote plan V3_3_0_18, found while patch 334 was checked (root cause RC504, finding W462). Ours: upstream's reader
has the same code.

- **The cause.** The MusicXML reader places the clef changes once every part is read, by the meter and the divisions
  of the last bar it read. One at a barline belongs at the end of the bar before, and was put one step past the length
  of the piece's last meter: in a longer bar it stood before that bar's last notes. In a bar where its staff has no
  notes, the gap before it was counted in the last part's divisions.
- **The standard.** MusicXML 4.0: `<divisions>` and `<time>` are each part's own, and hold until the part changes
  them. A clef at a barline stands before it, unless `@after-barline` says otherwise.
- **The fix.** A clef change keeps the divisions it is counted in, and one at a barline stands after everything in the
  bar before.
- **What it changes.** Liszt's Liebestraum No. 3 (public Catalog): the left hand's clefs of bars 26 and 62 stand at
  the bar's end. No licensed song changes.

### 334. A later part's meter change is read whole (tb.82)

MuseNote plan V3_3_0_18, found while patch 333 was checked (root cause RC503, finding W461). Ours: upstream's reader
has the same code.

- **The cause.** Of a `<time>` in a part after the first, the MusicXML reader read the `<beat-type>` alone and went on
  by the count of the meter that part begins in. By that length it says whether a rest fills its bar and whether a bar
  is full: from the change on, a rest of the whole bar was a dotted rest, and a full bar was marked as one its notes
  do not fill.
- **The standard.** MusicXML 4.0: a part's attributes are its own, and `<time>` gives both the count and the unit.
- **The fix.** The change is read by `ReadMusicXMLMeterSig`, as the first part's is, into a definition that is thrown
  away (`ResolveStaffChanges` makes the signs, as before), and it takes no id.
- **What it changes.** Chopin's Ballade No. 1 (public Catalog): 502 dotted rests of the second piano are rests of the
  whole bar. A House Is Not A Home, bar 39 of its live version, and the bars of its first that were marked as not
  full.

### 333. One place says where a beam begins and where it ends (tb.82)

MuseNote plan V3_3_0_18 (the owner's "I fix it in tb.82"; root cause RC502, findings W459 and W460), on patch 276.
Ours.

- **The cause.** Dolet for Sibelius before its version 4 writes no beam's end. It copies each note's own Sibelius
  setting (start, middle, end) as MusicXML's begin, continue and end, and in Sibelius a rest parts a beam by itself,
  which no mark says: 5,394 beams in 133 song files have no end. Its maker's version history lists the fault as mended
  in 5.4. Patch 276 ended such a beam at the last marked note before the next begin, over every rest and barline; and
  a beam whose first mark is "continue" was never begun. Notation Composer leaves out begins and ends too (128 files).
- **The standard.** MusicXML 4.0, `<beam>`: a beam goes from its begin over its continue marks to its end. It does not
  say what a missing begin or end means. The Sibelius Reference Guide (4.15 and 4.17): "start" parts a note from the
  one before it, "end" from the one after, "middle" joins it to both, and a rest parts a beam unless an option says
  otherwise.
- **The fix.** `LastNoteOfBeam` alone says where a beam begins and where it ends. In a file of Dolet for Sibelius
  before 4, told by its `<software>`, the marks are settings: notes with no rest between them are in one beam where
  the first is "begin" or "continue" and the next "continue" or "end", over the barline too. In every other file a
  beam goes from begin to end, as on tb.81; one with no end goes over no rest that a beat starts on or in, nor over a
  barline beside a rest; and marked notes in a row with no beam open are a beam from the first. Every note keeps its
  id, and a new beam takes its first note's.
- **What it changes.** 135 song files, 79 of them current: 289 beams in 54 current songs ran on over a rest or a
  barline (Angels, Don't Speak, Fallin'), and 295 in 55 were not drawn (Bohemian Rhapsody, Hero, Night Life). Nothing
  sounds otherwise. Of MuseSync's 24 starters, 3 change.
- **Left.** A beam that begins or ends inside a tuplet is nested in MEI's tree and drawn to the tuplet's edge (three
  song files): MuseNote finding W463.

### 332. Plaine and Easie has a rest for a cue note (tb.82)

MuseNote plan V3_3_0_15 (root cause RC486, findings W440 and W436), on patch 329. Ours: upstream's writer has the same
code.

- **The cause.** The Plaine and Easie writer wrote every `<note>` as a note. The format has no note that is not
  played, so a copy sounded what its score keeps silent.
- **The standard.** MEI Guidelines v5, 4.3.8: a cue note is "not to be played or sung by the corresponding musician".
  Plaine and Easie has the rest (`-`) for time in which nothing sounds, and no hidden one, which is why the writer
  makes a rest of a `<space>` too.
- **The fix.** A cue note, or a chord of them, is written as a rest of its length by `WriteSilence`, which writes the
  score's own rests as well and keeps a fermata. A silent grace note, which takes no time, leaves nothing. Of a chord
  that plays, the top note that is played is written. A beam of cue notes alone loses its braces, which hold notes.
- **What it changes.** The Plaine and Easie copies of 2 of the 19 files with small or cue notes: Girl (3 places) and
  La Campanella (2). The app writes this format from its export sheet.

### 331. What Humdrum and Volpiano draw small is small, and plays (tb.82)

MuseNote plan V3_3_0_15 (root cause RC486), on patch 329. Ours: upstream's readers have the same code.

- **The cause.** The Humdrum reader made a cue note (`@cue`) of each of its three "cue size" forms (`*cue`, the
  signifier, the note parameter `cue`), and the Volpiano reader made one of each liquescent.
- **The standard.** Humdrum's forms are of size: "`*cue` = display notes in cue size". A liquescent is a note head of
  small size ("Notenköpfe in kleiner Größe (Liquescens)", the font's own page), and it is sung. MEI says a size by
  `@fontsize`; its `@cue` is a note that is not played.
- **The fix.** Each is `@fontsize="small"`.
- **What it changes.** With `midiNoCue` these notes play. On the page nothing moves: a small note is drawn as a cue
  note was.

### 330. MusicXML's cue note and its note of cue size are two things (tb.82)

MuseNote plan V3_3_0_15 (root cause RC486, findings W440 and W436), on patch 329. Ours: upstream's reader has the same
code (6.5.0 and develop).

- **The cause.** The reader made a cue note of `<cue/>` and of `<type size="cue">` alike.
- **The standard.** MusicXML 4.0, `<cue>`: "A cue note is a silent note with no playback. Normal notes that play can
  be specified as cue size using the `<type>` element. A cue note that is specified as full size using the `<type>`
  element will still remain silent."
- **The fix.** `<cue/>` is `@cue`, `<type size="cue">` is `@fontsize="small"`, and `<cue/>` with `size="full"` is both
  `@cue` and `@fontsize="normal"`. A chord is a cue's, and small, when all its notes are.
- **MuseScore before 3.5** wrote `<cue/>` on the first note of every small chord, one that plays too (`exportxml.cpp`,
  2.0.2 to 3.4.2); from 3.5 on, on a small note that does not play. In a file whose `<software>` names one of those
  versions, `<cue/>` says a small chord. The Moonlight's run in bar 188 is written so, and must sound.
- **What it changes.** What plays, only where `midiNoCue` is set: with it, seven pieces lose the notes their files
  keep silent (Good Riddance 158, Girl 24, Arriverderci Roma 14, Cry Me A River 7, Close to you 6, Chopin's Ballade
  No. 1 and La Campanella 2 each). On the page, 6 of the 19 files with small or cue notes, each with the same bars on
  every line: a hidden note of `<cue/>` and `size="full"` is measured at full size, as its file says (Good Riddance,
  both files, Arriverderci Roma, Cry Me A River, Close to you), and in the Moonlight's bar 188 the other notes of two
  chords are small like their first.

### 329. A cue note is not played, a small note is, and the model holds both (tb.82)

MuseNote plan V3_3_0_15 (root cause RC486, findings W440 and W436). Ours: upstream (6.5.0 and develop) has the same
code, and the option.

- **The cause.** Notes, chords and rests had no size of their own, so the readers wrote a small one as a cue note. MEI
  before 4 has `@size`, and any value of it became `@cue`.
- **The standard.** MEI 5: `@fontsize` is of note, chord, rest and mRest; a note, a chord, a beam and "a complete
  layer" can be marked as cue (Guidelines v5, 4.3.8). MEI's own upgrade "Replace 'cue' with 'small' in @fontsize;
  rename @size to @fontsize" (music-encoding/encoding-tools, `mei30To40.xsl`).
- **The fix.** The four classes read and write `@fontsize`. A size below the full one is drawn at the engine's cue
  size; a note's own size goes before a cue's, so a full-size cue note is drawn full. MEI before 4 is upgraded as MEI
  does it. `Note::IsCueNote` asks the note, then its chord, its beam and its layer, and `midiNoCue` leaves out of the
  MIDI and the timemap exactly the notes it names; it knew only a note's own `@cue` and a layer's, so a chord's was
  played. A silent grace note takes no time from the note it stands before.
- **A note's chord.** `PrepareCueSizeFunctor` looked at a note's chord in a branch no note reached (a note has `@cue`
  itself), so the notes of an MEI `<chord cue="true">` were drawn full on a small stem.
- **What it changes.** Without `midiNoCue`, no song's MIDI or timemap. The app sets it from this engine on.

### 328. A character that no font of the app has is as wide as Unicode says (tb.82)

MuseNote plan V3_3_0_12 (root cause RC481, finding W432), on patch 326. Ours.

- **The cause.** Text in Chinese, Japanese or Korean, the fullwidth forms and the ideographic space are in neither the
  text font nor the music font. The engine measured each as an "o", half an em, and the font of the reader's system
  draws it a whole em wide.
- **The standard.** Unicode's UAX #11, East Asian Width: a character that is Wide or Fullwidth takes the whole square.
- **The fix.** Such a character is measured as one em wide, with OpenType's usual 0.12 em of it under the baseline.
  The ranges are those of Unicode 16.0's EastAsianWidth.txt.
- **What it changes.** Chaka Khan's Korean credit, and the Japanese and Chinese credits of Nada Sosou and Whatever
  Lola Wants. Every other character is measured as before.

### 327. A music sign in a text is written in the music font (tb.82)

MuseNote plan V3_3_0_12 (root cause RC479, finding W429), on patch 326. A port of upstream's 1c03afb06 (Simon
Waloschek, 2026-10-07, in 6.5.0) onto 6.2.0's `DrawText`.

- **The cause.** The engine measures a character that its text font lacks with the music font, where that font has it,
  and wrote it in the run of the text font. Of ♭ ♮ ♯ the app's text font has ♯ alone, so a flat in words was drawn by
  a font of the reader's system, apart from its letter, and the words after it touched.
- **The standard.** CSS Fonts 4, section 5: the font is chosen for each character, the fonts named first. Upstream
  6.5.0 writes such a character in a `<tspan>` of the music font.
- **The fix.** `SvgDeviceContext::DrawTextAsTspan`, upstream's: a run of characters that the text font lacks and the
  music font has is written in a `<tspan>` of the music font, upright and at the text's size, the font it is measured
  with.
- **What it changes.** A flat in a word stands beside its letter, and so does a sharp. Chord symbols keep their own
  signs (`DrawHarmString`). The flat is the staff's, and hangs below the line, as upstream draws it: MuseNote finding
  W473.

### 326. Text is measured with the font that draws it (tb.82)

MuseNote plan V3_3_0_12 (root cause RC480, finding W431). Ours; upstream 6.5.0 measures from the text font's own file.

- **The cause.** `data/text/Times*.xml` are upstream 6.2.0's, 185 characters a face. They name each letter beyond
  ASCII by its UTF-8 bytes ("é" as `C3A9`), which is read as another code point, so every such letter was measured as
  an "o". 25 to 53 of a face's 185 have no advance (A, D and G; in italic every digit and many small letters), and
  were measured by their ink.
- **The standard.** OpenType: a character's room is its advance in `hmtx`, by the glyph its `cmap` gives. SVG 1.1 lays
  text out by the same advances.
- **The fix.** `fonts/generate_text_metrics.py` (new) writes the four files from the four font files that draw "Times"
  in the apps (Tinos 1.340, which has Times New Roman's advances): every character the font has, 3,060 a face, by its
  code point. An advance of 0 is one, that of a mark drawn over the letter before it. Pairs of letters are not kerned:
  a pair is drawn as wide as it is measured or closer.
- **What it changes.** The words of nearly every song move a little, as the room for them is what they take. Of the
  gate's 3,842 scores, 391 end a line at another bar for it (112 have a line more, 6 one fewer). In the others the
  farthest sign moves less than a millimetre of an A4 page, but where a last line is now full enough to be stretched.
  Nothing is read or played otherwise.

**Gate of tb.82** (tb.81 against tb.82, each with the app code and the text data it ships with; one run, 2026-12-22
23:23 to 2026-12-23 17:12, scratch `gates82`). 88 steps, 87 as they should be. The other was the native suite, where
two older cases expected the old text: RC240's word fits its line from page width 780 now, and RC401's coda sign in
plain words is drawn in the music font. They expect that now, and the suite was run again. Native: 1,061 of 1,061
cases in Release (302,175 assertions; tb.82's 31 alone pass; 0 leaks); under ASan with UBSan 1,057 of 1,059, then the
two corrected ones, no report. Parity, 27,329 outputs of the inputs tb.81's gate had: 348 MEIs and 3,841 pages differ,
each on its patch's list. The MEI of 116 songs says something else: the beams of 105 (333), the cue and small notes of
9 (330) and a later part's meter in 2 (334). The other pages differ by their text alone (326 to 328). None of them
plays otherwise. No note, chord or rest takes another id (11,928 MEIs, `tool/parity/ids_kept.py`; one dotted rest of A
House Is Not A Home v2 is a rest of the whole bar now, by the id it had); seeded ids the same on a fresh thread, 4,124
of 4,124; 4,518 inputs read back from their MEI as they were. Of the 282 songs published since tb.81's gate, compared
by themselves, 31 have another MEI, 30 by 333 and one by 334. No empty attribute. Every corpus input under ASan and
UBSan: no report, and no exit code other than the plain run's in 17,292. Four new guards read all 4,059 song files and
25 Catalog pieces in other formats: 120,376 beams begin and end where their files' marks say (on tb.81, 105 files' do
not); 367 cue notes are left out of the time map on every pass, and 1,857 small ones are not; 790,936 texts are as
wide as the font that draws them; and every piece is read, drawn and played the same whether its objects lie at rising
or at falling addresses. The export gate on the corpus (4,104 songs, the 1,779 live ones among them): no mark moved.
It refused three songs, as it did on tb.81: they hold a chord symbol marked as an alternative, for which the exports
had no rule (MuseNote finding W504). With the rule, all 4,104 were exported again, and only those three changed. The
copies differ from tb.81's in the beams of 333's songs, in the 10 songs with cue or small notes (Humdrum leaves a cue
note's time empty) and in A House Is Not A Home (334). Leaks: every song (3,692) and every Humdrum read-back (4,104),
0. The frozen readers' MEI is the same (3,798 MusicXML and 194 ABC files). MuseSync's 24 starters: 3 draw their beams
otherwise (333), most place their words otherwise, none plays otherwise. The render history (0 boxes moved), the
reader's switch (0 song-widths drawn otherwise than loaded), the taps (0 broken) and the locator (0 failures) are as
on tb.81. The lyric gate judges 873 songs' words otherwise, as they have another width; in one line of Heart of Glass
v1 (a replaced file), at the narrowest width, two words overlap. The engine says 11,058 messages for tb.81's 11,060:
the beam span over notes that take no beam is gone (333).

**Copies saved before tb.82** (AGENTS.md, "Saved copies"). The MEI that tb.77, the engine of MuseNote 3.2.0, writes of
4,147 inputs was read by tb.81 and by tb.82. Each plays the same notes at the same times and has the same bars on the
same pages; only the room of words is another (326 to 328). A copy keeps the beams, clefs and rests its reader gave
it. Its cue notes are the exception, and not the engine's: a copy saved before patches 329 and 330 says `@cue` of
small notes and of silent ones alike, and MuseNote gives each of them `@fontsize="small"` once (V3_3_0_15,
`CueSizeRepair`), so that it goes on sounding.

### 309. A D.C. or D.S. is its ending's way back each time, and the endings go on by their numbers (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC396, finding W325), on patch 79 (RC74). Ours.

- **The cause.** The order of play took a D.C. or D.S. in an ending the last time that ending is played, and after
  any jump back played the last of the endings alone. Where the jump is the ending's only way back, the endings
  between were skipped: of "1. D.C.", "2. D.C." and "3." the second was never played, and "1, 2. D.C." was played
  twice in a row, back with no sign, before its D.C. was taken.
- **The standard.** MusicXML 4.0, `<ending>` number: "Indicates which times the ending is played", and "it can also
  indicate whether an ending is played during a larger dal segno or da capo repeat".
- **The fix.** An ending with no repeat sign of its own is left by its D.C. or D.S. each time it is played, while the
  endings name a time after it; when the play comes to them again, they go on with the next time they name. Each such
  way back is taken once, as MuseScore takes a jump once in each time through (`RepeatList::unwind`): once the
  endings are over, a later jump leaves the last of them, as before.
- **What it changes.** Seven Nation Army (live) plays its third verse, and no other song changes. A repeat that first
  stands after a jump back is still not played: MusicXML's `after-jump` default, kept by MuseNote plan V3_2_0_13.

### 308. The words under a grace note move no beam (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC395, finding W324). Ours: upstream's develop has the same code.

- **The cause.** `AdjustBeamsFunctor::VisitLayerElement` keeps a beam clear of what stands under it, and asked a
  grace note's words too, before they have a place. A `<verse>` has no box: its top is the lowest int, and the beam
  went there, and the staff with it (about -2.1 billion).
- **The standard.** The words make way for the beams. MuseScore 4.6.0 lays a system's beams out first and reads no
  lyric there (`systemlayout.cpp`, `beamlayout.cpp`), then moves each verse clear of the staff's notes and beams
  (`lyricslayout.cpp`, `checkCollisionsWithStaffElements`); the engine places every other verse's line once the beams
  are.
- **The fix.** A `<syl>` or a `<verse>`, and anything with no box, is passed over.
- **What it changes.** With patch 276's beams, a staff of Beautiful, Under the Bridge and It Ends Tonight stood off
  the page; now every beam, tie and staff of the 405 songs tb.81 changes stands in its place, each measured. tb.80
  draws none of these songs so, but it does a small score of its own (the case).

### 289. A sign inside an ending is met where it stands (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC394, finding W323), on patch 274. Ours.

- **The cause.** The order of play played all of an ending's parts before it looked at their signs: the bars after a
  Fine in an ending were played again after the jump, and those after a D.S. there before it.
- **The standard.** MusicXML 4.0, `<sound>`: dalsegno "Indicates the starting point for a backward jump to a segno
  sign", tocoda "Indicates the starting point for a forward jump to a coda sign", fine "Follows the final note or
  rest in a movement with a da capo or dal segno direction".
- **The fix.** The signs of each part of an ending are met at that part's end, and the parts after it are played when
  the play comes back. Where nothing else plays the bars after the sign, its file wrote it ahead of the ending's end,
  and it is met there as before: "Fine" over the first of the last two bars (the Merry Widow, I Cain't Say No).
- **What it changes.** No song of the catalog changes, nor any of the nine corrected files of finding W334: they
  write their signs where both rules meet them (the Merry Widow and I Cain't Say No put their Fine over the first of
  two last bars that nothing else plays). A user's file with a D.S., a Fine or a To Coda inside an ending of several
  bars is played from where the sign stands.

### 288. A meter's beat is a whole note over its unit (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC292, finding W254), on patch 193 (RC277). Ours.

- **The cause.** `MeterSig::GetUnitAsDur` gave a meter's unit as a note value, up to a thirty-second: any other, the
  3 of 6/3 or a 64, was a quarter. A mark placed by its beat, a beat repeat and a whole-bar rest were timed by it.
- **The standard.** MEI 5, `<meterSig>` @unit: "the beat unit, that is, the bottom number of the meter signature";
  @tstamp counts beats "as expressed in the written time signature".
- **The fix.** `MeterSig::GetAlignmentUnit` gives 1 / @unit of a whole note (a quarter for a meter with none),
  wherever a beat turns into time: timestamps, beat repeats, whole-bar rests and the order of play. `GetUnitAsDur` is
  gone.
- **What it changes.** No song of the catalog is in such a meter. A user's score in 6/3, 3/3, 2/6, 4/64 or 5/12
  places its marks and its rests by its own beat.

### 287. A Humdrum note below octave 0 is left out, its time kept (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC340, finding W284); the owner's call (2026-12-15: "Leave the note
out"). Ours.

- **The cause.** The reader gave such a note octave 0 and no name, and `Convert::base40ToKern` took the octave of a
  pitch below 0 toward 0, so the transpose filter named it another note (an A of octave 0 for a C below it).
- **The standard.** MEI 5's data.OCTAVE is 0 to 9, and **kern spells any octave ("Successive octaves are designated
  by letter repetition"): `CCCCC` is the C below octave 0. MEI 5's `<space>` is "A placeholder used to fill an
  incomplete measure, layer, etc. most often so that the combined duration of the events equals the number of beats
  in the measure".
- **The fix.** The reader writes such a note as a `<space>` of its length and says so; a chord loses that tone alone,
  and a grace note leaves nothing. `base40ToKern` spells a pitch below octave 0 by its own octave. A note above
  octave 9 keeps its pitch, as patch 33 has it: the engine reads it back and draws it.
- **What it changes.** No song: none of the parity set's 189 Humdrum files has such a note.

### 286. A mark placed by its beat is written in Humdrum (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC359, finding W291). Ours.

- **The cause.** `Tool_mei2hum` found a mark's note by its @startid alone: a fermata, trill, mordent, turn, arpeggio,
  fingering, slur, glissando or octave line placed by its @tstamp was dropped, some without a word.
- **The standard.** MEI 5 places a control event by either: @startid, "a reference to the first element in a sequence
  of events to which the feature applies", or @tstamp, "the onset time in terms of musical time, i.e.,
  beats[.fractional beat part], as expressed in the written time signature".
- **The fix.** Before the marks are linked (`linkMarksByBeat`), each with a beat alone is given the note or chord
  that starts at that beat on its staff (for a fermata, a rest too), in its layer where it names one, in its staff's
  meter, through tuplets and tremolos and past grace notes; a line's end by its @tstamp2, or the last note before it.
  A mark at a beat where nothing starts is said.
- **What it changes.** Marks placed by their beat come back from a Humdrum copy. None of the tb.81 gate's 3,822 songs
  has one (a MusicXML file sets each mark at its note); a user's MEI may.

### 285. A text's white space is XML's, in every locale (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC365, finding W296), on patch 55. Ours.

- **The cause.** `LeftTrimLaidOut` and `RightTrimLaidOut` (`vrv.cpp`) told white space by `iswspace`, which is the
  locale's: Android counts a no-break space in every locale, Apple's systems outside "C" only. A no-break space by a
  line break was taken off on one phone and kept on another, and where it was all of the text the element was not
  made, and every later id moved.
- **The standard.** XML 1.0, 2.3: "S ::= (#x20 | #x9 | #xD | #xA)+". pugixml, the engine's parser, holds the same
  four (`ct_space`).
- **The fix.** The four characters, in every locale.
- **What it changes.** No song read from MusicXML changes. The page header the Humdrum reader builds keeps its
  no-break spaces in every locale: all 185 of the parity set's Humdrum files read so now, as tb.80 read them in the C
  locale alone (an iPhone's).

### 284. A part's staff line counts go to the staves their numbers name (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC366, finding W297). Ours.

- **The cause.** `Tool_musicxml2hum::insertPartStria` wrote every `<staff-lines>` count of a part on its first staff:
  a second staff's count became the first's.
- **The standard.** MusicXML 4.0, `<staff-details>` number: "the staff number from top to bottom within the part. The
  value is 1 if not present."
- **The fix.** Each count goes to the staff its number names, or to the first where it names none.
- **What it changes.** Where the engine reads MusicXML through Humdrum (`inputFrom` "musicxml-hum"), which no app of
  ours does.

### 283. A tempo in words keeps them in Humdrum, with no speed (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC358, finding W290). Ours.

- **The cause.** The converter left out a `<tempo>` with words and no speed, with a warning; and the reader took a
  tempo text with no `*MM` before it for a repeated one, and dropped it.
- **The standard.** MEI 5's `<tempo>` is "Text and symbols descriptive of tempo, mood, or style", its @mm optional.
  Humdrum's `*MM` is a speed, "always given in quarter-durations per minute" (User's Guide, ch. 6).
- **The fix.** The converter writes such a tempo as its layout line alone, and the reader keeps a tempo text with no
  `*MM` before it as a tempo in words.
- **What it changes.** A tempo in words with no speed comes back from a Humdrum copy. Of the tb.81 gate's 3,822 songs
  one has such a tempo, Where the Boys Are ("Very slow").

### 282. The words before a Humdrum text's line break are kept (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC357, finding W290). Ours.

- **The cause.** `HumdrumInput::addTextElement`, splitting a text at a music sign, kept a line break before the sign
  where the text before it was that break alone or began with it: the words before a break were dropped, and of two
  breaks one ("Swing\n[eighth] = 120" lost "Swing").
- **The standard.** In a Humdrum layout text, "\n" "means a line break" (humlib); nothing else in the text is layout.
- **The fix.** The words before the last break are kept as text, then the break.
- **What it changes.** A Humdrum text such as "Swing\n[eighth] = 120" keeps its words; none of the parity set's
  Humdrum files has one.

### 281. A whole number past what an int holds is not read as another (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC360, finding W292). Ours.

- **The cause.** The readers read a file's whole numbers by `std::atoi`, `std::stoi` or into a `short`: 99999999999
  was 1215752191, 99999999999 sharps one flat, and nothing was said. In the PAE reader (five forms of a time
  signature) and a selection's measure range, `std::stoi` threw out of the library and ended the process.
- **The standard.** CERT C ERR34-C: the `atoi` family has "undefined behavior if the value of the result cannot be
  represented"; `std::stoi` throws `std::out_of_range`.
- **The fix.** One function, `vrv::ToInt` (`vrv.h`; the MusicXML reader's own, made the engine's): the number, or
  none, with a warning that names it. The MusicXML, ABC, PAE and MEI readers, the attribute reader
  (`libmei/addons/att.cpp`), the selection and the transposer read with it, and each takes its own path for a number
  it cannot read. The Humdrum reader is left: it catches what it throws and refuses the file.
- **What it changes.** No song of the catalog changes. Five Plaine & Easie time signatures and a too-long measure
  range no longer end the process; a number past an int is said, and none is read as another.

### 280. An ABC syllable has its place in its word (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC390, finding W319). Ours: upstream's develop has the fault.

- **The cause.** The ABC reader gave every syllable a hyphen follows the word position "m", where a word's first is
  "i", and a word's last or only syllable none.
- **The standard.** MEI 5's @wordpos: "i" (initial), "m" (medial), "t" (terminal) and "s" (single). ABC 2.1, 5.1: "-
  (hyphen) break between syllables within a word".
- **The fix.** The reader knows whether a word began before a syllable, on its line of words or the one before, and
  writes all four.
- **What it changes.** All 66 of the parity set's ABC files (MuseNote's exports) gain their word positions. The page
  is the same: the engine draws "i" as "m", and "t" and "s" as none.

### 279. A wedge has a **dynam column of its own where something stands under it (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC428, finding W364). Ours.

- **The cause.** `Tool_mei2hum` wrote every dynamic and wedge sign of a staff in one **dynam column. A dynamic under
  a wedge, or another wedge's sign, stood between the wedge's signs, where a reader finds no end to it: the wedge
  came back as the words "cresc.".
- **The standard.** Humdrum's **dynam (User's Guide, ch. 28): `<` and `>` begin a crescendo and a diminuendo, `[` and
  `]` end them, and "Between the beginning and end points, continuation signifiers are encoded". MEI keeps a wedge
  and a dynamic apart (`<hairpin>`, `<dynam>`).
- **The fix.** `placeHairpins` gives each wedge the first column free between its signs, and a dynamic under one,
  with its layout lines, the first column where it stands under none; humlib's grid writes as many **dynam columns as
  a part needs (`GridSide`, `HumGrid`). The reader takes them back to one staff.
- **What it changes.** A wedge over a dynamic or over another wedge comes back from a Humdrum copy as a wedge
  (Compose makes such scores). None of the tb.81 gate's 3,822 songs has one, and no song's copy has a column more.

### 278. A beam across systems has no slope where its notes stand at one place (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC304, finding W265). Ours.

- **The cause.** `BeamSpanSegment::AppendSpanningCoordinates` divided by the width between a beam's first and last
  notes, which is 0 while the page is measured, before they have their places: the slope was no number, and the
  beam's ends were cast from it.
- **The standard.** C++ [expr.mul]: division by zero is undefined; [conv.fpint]: a float-to-int conversion is
  undefined "if the truncated value cannot be represented in the destination type". The fix goes where the number is
  made, not where it is cast.
- **The fix.** `BoundingBox::CalcSlope`, the engine's own: no slope for one note, nor at one x.
- **What it changes.** Nothing drawn changes. The memory checker's three reports, in songs with finding W272's beam
  spans, are gone.

### 277. A glissando has no height per width where its ends stand at one place (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC303, finding W265). Ours.

- **The cause.** `View::DrawGliss` took the tangent of a glissando's angle at an accidental before its end. While the
  page is measured both ends stand at one x: the angle is a right one, and its tangent, past any int, was cast into a
  coordinate.
- **The standard.** C++ [conv.fpint], as for patch 278.
- **The fix.** No height per width where both ends stand at one x.
- **What it changes.** Nothing drawn changes. The memory checker's report in My Man's Gone Now v2 is gone.

### 276. Where a beam ends is found in one place (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC321, findings W272 and W280); the plan's change approved
2026-12-20. Ours: upstream's develop reads beams as 6.2.0 does.

- **The cause.** Five places in the MusicXML reader found a beam's end each in its own way, none by the beam's group:
  the first "end" of any voice, a secondary break taken for an end, a begin inside an open beam passed over, the
  tuplet's own rule, and `CloseBeamSpan` closing any open span of the staff or the layer. A beam its file never ends
  ran on to another's end, in any voice and over any number of bars (bar 1 to bar 22 in How Deep Is Your Love). The
  Humdrum reader counted every `L` and `J`: a beam never closed took the bar's other beams with it, or ran bars
  ahead.
- **The standard.** MusicXML 4.0, `<beam>`: "Beaming groups are distinguished by being in different voices, and/or
  the presence or absence of <grace> and <cue> elements". Humdrum: "The beginning and ends of beams are signified by
  the upper-case letters L and J".
- **The fix.** One function, `LastNoteOfBeam`, gives a beam's last note, and every place asks it: the beam's begin
  and its group's marks after it, over rests and over the barline, to its end; where the marks go on straight after
  that end, or give none, the last marked note before the group's next begin or a note with no mark (Dolet 3 for
  Sibelius and Notation Composer write "continue" on a beam's last note; OpenSheetMusicDisplay closes such a beam
  so). In Humdrum a beam is a pair humlib finds (`beamReaches`: over a barline only where every note between can
  stand under a beam). Every note keeps its id: what a begin makes takes the id it took on tb.80, where it took it (a
  beam made where a beam span was takes the span's), one that makes nothing still takes it, and one made where
  nothing was is named after its note, outside the sequence.
- **What it changes.** 257 songs (189 current, 128 of them live) are beamed as their files mark them: 13,622 beams
  more and 13,745 beam spans fewer, every note with its id. Every beam of the changed songs was measured: each is one
  voice's run from its begin to its end, where tb.80 had 1,116 notes of a quarter or longer under beams in 116 songs.
  55 of the parity set's Humdrum files have their beams read by their pairs. In 4 of them the text runs (`<rend>`)
  after a beam span the reader no longer builds take other ids. Nothing MuseNote stores moves: its marks, takes and
  bar readings name notes, chords, rests and bars, and a Humdrum file names those by their places in it
  (`note-L117F1`, `measure-L9`). Over the 251 parity inputs that read otherwise, 5,878 bars and 18,544 notes, chords
  and rests keep their ids; over the 3,689 songs, 158,756 bars and 661,179 notes, chords and rests.

### 275. An ending is moved whole to where the order first plays it (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC393, finding W322), on patch 74 (RC62). Ours.

- **The cause.** The copy that plays a score (`ExpansionMap::Copier::Play`) left a part of an ending where it is
  written, also where the order plays it after music written further on; and of an ending whose part the order plays
  by itself, the parts it never plays were kept, and heard.
- **The standard.** MEI 5's `<expansion>` is how a section is "programmatically expanded into its 'through-composed'
  form": each part where the order plays it, and only those it plays.
- **The fix.** The ending is moved whole to where the order first plays any part of it; where another part of it was
  played before, by itself, the part is taken out of it; and a part of it the order never plays is removed.
- **What it changes.** Three songs play otherwise, all old versions (Everything, Till There Was You, Livin' La Vida
  Loca); no current song changes.

### 274. The play goes back at a repeat sign or a jump alone (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC384, findings W333 and W334), on patch 63 (RC27). Ours.

- **The cause.** After an ending the order of play went back for any later ending, whether a repeat sign closes the
  ending or not (RC27's leave for files that leave the sign out): a second ending that is a D.S. al Fine's was played
  in the middle of the song, and the first ending's bars twice (Carol, the Bridal Chorus).
- **The standard.** MusicXML 4.0, `<repeat>`: "The start of the repeat has a forward direction while the end of the
  repeat has a backward direction"; `<ending>` number: "it can also indicate whether an ending is played during a
  larger dal segno or da capo repeat".
- **The fix.** The play goes back at a repeat sign or a jump alone. Where nothing in the file could ever bring the
  play to an ending (no repeat, number or jump), the file left out its sign: the play goes back to it once from the
  ending before it, as before, and the log says so (the owner's word, 2026-12-20). A Fine or a jump in an ending
  after the one just played is not met.
- **What it changes.** Six current songs play in a new order, each ending now as often as its number names: All My
  Love, Carol and the Bridal Chorus (live), Home Among The Gum Trees v2, Lollipop and Mary in the Morning (listed for
  later); and five old versions. A song whose file leaves out the sign plays as before, and the log says so; in a
  file whose measures have no number (an ABC file's) the log names the measure by its place.

### 273. A staff its file gives no clef has a treble clef (tb.81)

MuseNote plan V3_3_0_05, Amendment 1 (root cause RC392, findings W310 and W309); the owner's call (2026-12-15: "Draw
a treble clef"). Ours.

- **The cause.** A staff with no clef was drawn with an empty one (no shape, line 0): its notes stood where a treble
  clef puts them (`Clef::GetClefLocOffset`), its key signature where an alto clef puts it (`KeySig::GetOctave`'s
  default), an octave lower, and no clef was drawn. A clef sign "none" made no clef: the notes after it stood by the
  clef before it.
- **The standard.** MusicXML 4.0 makes `<clef>` optional and names no default; of the sign "none" it says "notes
  should be displayed as if in treble clef". MuseScore 4.6.5 gives a staff with no clef a G clef on line 2 whatever
  its instrument, and a drum part a percussion clef; OpenSheetMusicDisplay and LilyPond start from a G clef too.
- **The fix.** After the import (`GiveStavesTheirClefs`) each staff with no clef is given one: the clef at the start
  of its first measure where its file writes it after another staff's notes, or else a treble clef (a percussion clef
  for a drum part). The sign "none" is a treble clef not shown. A clef with no shape, which an MEI may give, keys its
  signature as a treble clef. Made where 6.2.0 made none, it takes no id of the sequence: it is named after its
  staff's definition, or its staff for a change in mid-piece (`NewBesideSequence`, patch 325's).
- **What it changes.** 29 song files (19 current, 13 of them live) have their clef, and their key signatures stand
  with their notes: each draws as the same file with a treble clef written in. No note moves.

### 271. A tie is held over a jump into a note the score writes an arc into (tb.81)

MuseNote plan V3_3_0_05 (root cause RC387, finding W316), on patch 60. Ours.

- **The cause.** The order of play held a tie in a pass only where its two notes are played one after the other
  (`FollowSpansInOrder`, patch 60). The arc into a later ending never is: that ending's first note was struck again,
  though the score holds it. And an arc placed by its time counted for none: the Humdrum reader writes the arc into a
  second ending so, from that ending's barline (`hanging-initial-ending`).
- **The standard.** MusicXML says nothing of a tie over a jump. MuseScore 4.6.0 plays it held: the note jumped to has
  an incoming tie (`TieJumpPoint`; `tie.cpp`, `utils.cpp`, `noterenderer.cpp`). MEI 5's `<tie>` "Must have one of the
  attributes: startid, tstamp, tstamp.ges or tstamp.real": it may start at a time, as at its bar's barline.
- **The fix.** A tie whose end a pass does not play is held over the jump where the play goes on, from the bar
  written before it, with a note of its pitch that the score writes an arc into: a later ending's first note, a
  coda's. An arc into a note is a tie that ends on it from another bar: from its start note's bar, or, placed by its
  time, from its own bar or from the barline before its first beat. Such an arc itself, never played from its start
  to its end, is no tie of the note it is written from.
- **What it changes.** 26 songs (9 current, 3 of them live: Chan Chan, Hurt, It Had To Be You v2) hold the note at a
  later ending's start in their MIDI; their timemap and their page are the same. Their Humdrum copies hold it as they
  do: the tb.81 gate found 12 that struck it again, and none of the parity set's Humdrum and MEI files plays
  otherwise.

### 270. A tie with no stop ends on the note of its pitch that starts where it ends (tb.81)

MuseNote plan V3_3_0_05 (root causes RC299 and RC485, findings W261 and W439); the owner's call (2026-12-08: the
engine's rule). Ours.

- **The cause.** The MusicXML reader left out a tie whose file writes no stop, also where the note it runs into is
  there: neither drawn nor heard. A tie its file attaches to one note, a start and then a stop of it on that note, it
  read as a start no stop ends: left out, and then joined to the next note of its pitch by this patch's own rule
  (found by main for W435).
- **The standard.** MusicXML 4.0: "Ties that join two notes of the same pitch together should be represented with a
  <tied> element on the first note with type="start" and a <tied> element on the second note with type="stop""; of a
  start with no stop it says nothing. MuseScore 4.6.0's import ends such a tie on the note of the same pitch and
  spelling that follows it straight in its voice. And: "Ties that are visually attached to only one note, other than
  undamped ties, should be specified with two <tied> elements on the same note, first type="start" then type="stop".
  This can be used to represent ties into or out of repeated sections or codas." (MuseScore 4.6.5 joins that one to
  the next note too, measured; the standard is followed.)
- **The fix.** For each open tie the reader keeps the note of its written pitch that begins in its voice where the
  tie ends (over a grace note too); where the tie is still open at its measure's or its part's end, it ends there. A
  note another tie ends on is that one's. A tie with no such note is left out as before, and said. A stop after its
  note's own start, of the same tie (the same number, or neither has one), is an arc on that note to no note, as the
  Humdrum reader makes one, and joins nothing; a stop of another tie after it is a chain's (Chaka Khan's middle notes
  write their start, number 2, before the stop of the tie into them, number 1).
- **What it changes.** 3,071 ties in 232 songs are drawn and held, 165 of the songs current (108 live). In 24 of them
  the accidentals follow the new ties, as the engine places them for any tie: 65 notes lose a written accidental (58
  at a new tie's end, 7 later in its bar on its pitch) and 15 gain one. No song file writes a tie on one note; Chaka
  Khan's numbered chains are held as before. In the suite, one older case's tie on one note keeps its arc now
  (RC485).

**Gate of tb.81** (tb.80 against tb.81, 2026-12-22): one run on the tree tested before it (17:29 to 19:57, scratch
`gates81`). A first run (2026-12-21 and 22, `gates81.a`) had found what was mended for this one: 271's arc from a
barline, the tie on one note in 270, a patch 272 (ABC's "-" before the endings, tied into each of them; taken out, as
abc2midi joins it once, to the next note in the file), and the app's ABC export. Native: 1,029 of 1,029 cases in Release
(300,444 assertions; tb.81's 39 alone pass; 0 leaks); under ASan with UBSan 1,028 of 1,028, no report. Parity, 27,161
outputs: 1,940 differ, in 405 songs and in the Humdrum and ABC inputs, each on its patch's list. What plays changes in
266 songs: ties are held (270, 271), and the order of play is another (274, 275, 309). The MEI of 383 songs and the
drawing of 372 say something else (270, 273, 274, 275, 276, 309). No note, chord or rest takes another id (11,856 MEIs,
`tool/parity/ids_kept.py`); seeded ids the same on a fresh thread, 3,842 of 3,842; 4,236 inputs read back from their MEI
as they were. Of the 24 songs published since tb.80's gate, compared by themselves, 6 differ, all by 276 and 3 of them
by 270 too. No empty attribute. Every corpus input under ASan and UBSan: no report (tb.80: 13, which 277 and 278 end),
no exit code other than the plain run's in 16,164. The export gate on the corpus (3,822) and the live songs (1,579),
with the same app code on both engines: no export failed, no mark moved, and no copy of a live song plays worse than on
tb.80. Every MusicXML copy plays as its song; no Humdrum copy plays worse; abc2midi plays one ABC copy worse, Everybody
Hurts v1's (a replaced file), whose vamp after a D.S. it plays twice, as it takes no jump. The export gate still stops
on two kinds no song has any more (`beam@color` and `beam@type`: 276) and on 4 Humdrum differences of the format (RC174,
RC176), which are on both engines. Leaks: every song (3,692) and every Humdrum read-back (3,822), 0. The frozen readers'
MEI is the same (3,798 MusicXML and 194 ABC files). MuseSync's 24 starters: 3 draw their beams otherwise (276), none
plays otherwise. The render history (0 boxes moved), the reader's switch (0 song-widths drawn otherwise than loaded), the
lyric gate (no word over another, missing or under the smallest size; 10 songs' words a little smaller somewhere, 28
songs' larger), the taps (0 broken) and the locator (0 failures): as on tb.80 but for the patches' own changes. The
engine says 11,060 messages for tb.80's 15,281 (ties 270 no longer leaves out). New are 274's warning, in 48 inputs whose
files leave out the repeat sign before a later ending (MuseNote finding W438), and the Humdrum export's on a beam span
over notes that take no beam, in 2 (Everything and its v2: 276).

**Copies saved before tb.81** (AGENTS.md, "Saved copies"). The MEI that tb.77, the engine of MuseNote 3.2.0, writes of
4,147 inputs was read by tb.77, tb.80 and tb.81. No copy reads worse, so none needs a repair: 4,119 play as they did. 25
hold a note at a later ending's start that the copy's own arc ties, which was struck again (271; 5 of them live songs).
3 play their bars in the order the copy itself writes, which neither tb.77 nor tb.80 did (275: Everything, Livin' la Vida
Loca and Till There Was You, each replaced since). 22, which have a staff with no clef, draw its key signature with its
notes (273). Nothing else is drawn otherwise than on tb.80. What a reader writes otherwise since (270, 273, 274, 276, 280 to
285, 287, 289 and 309) does not reach a copy saved before: it holds what the reader gave then, so the ties its
file writes no stop for stay out of it, and its beams, its clefs and its order of play are the old reader's.

**Before the gate** (2026-12-21 and 22, in a copy on tb.80; MuseNote plan V3_3_0_05, "As built" and "The gate"). tb.81's
cases, 39 in `test_tb81_ties_engine.cpp`, `test_tb81_clef_order_beams_engine.cpp`, `test_tb81_humdrum_engine.cpp` and
`test_tb81_readers_layout_engine.cpp` (1,424 assertions): on tb.80, 34 fail for their own causes and 5 pass, as they
should (two show on the memory checker alone, two read the engine's source, one pins every note's id). Each of 59
breaks (each fix, or a condition of it, taken out in turn) fails its case; 277 and 278 taken out are reported by the
memory checker at their lines. The suite, 990 cases (299,020 assertions), with four cases' expectations changed by
design (270, 279, 286, 287), and under the memory checker tb.81's cases and 411 songs: no report. `leaks --atExit` on
tb.81's cases: none; `log_format_audit`: 0 of 301 sources. Each patch built by itself in the order of the commits, and
passed the cases it should, none failing that passed before; no stage moved a note id, and the last is the library tested.
All 3,689 songs against tb.80: no id of a bar, note, chord or rest moves (158,756 bars, 661,179 notes, chords and
rests); ties in 232 songs, beams in 257, clefs in 29 and the order of play in
15 change, as each entry says; every beam, tie and staff of the 405 songs that change, measured: none out of place
(on tb.80, in the same songs, 1,116 beams' notes of a quarter or longer, 181 beams longer or shorter than their notes,
178 staves with no clef). The endings guard: on tb.80 six current songs play an ending more often than its number
names, on tb.81 none.

### 325. An element built anew, or built no more, moves no id (tb.80)

MuseNote plan V3_3_0_04 (root cause RC473, finding W414), on patches 294, 301 and 302. Ours.

- **The cause.** Ids come from one sequence, and these patches have the MusicXML reader build an element more (a
  `<rend>` for words aligned by their `justify`, or ending at their bar's barline; a `<dir>` for a segno or coda that
  only a sound gives) or one fewer (a `<rend>` for words whose sound is no jump). Every later note took another's id, in
  50 songs.
- **The fix.** An element built anew has its owner's id with a name (`NewBesideSequence`) and takes none of the
  sequence; one built no more leaves its id untaken, as patches 188 and 222 do.
- **What it changes.** Every note, chord, rest and bar keeps the id tb.79 gave it, which MuseNote's marks and takes
  name.

### 324. A layout redone breaks the score as loading it does (tb.80)

MuseNote plan V3_3_0_04 (root cause RC472, finding W412). A port of upstream 507f513b1 (#4689, closes #4685), with a
part of ours.

- **The cause.** Two functions decide how a score is broken, by two rules. Loading (`Toolkit::LoadData`) takes the
  score's own breaks where its file holds any. Redoing (`Toolkit::RedoLayout`) took them only with a `<pb>`, and its
  line breaks alone (`breaks: line`) always.
- **The fix.** Redoing asks what loading asks, a `<pb>` or a `<sb>`: upstream's fix for the breaks as encoded, the
  same rule, ours, for the line breaks.
- **What it changes.** A score with line breaks and no page break keeps its lines when its layout is redone; one that
  holds no break, asked for its line breaks, is broken by the engine and not put on one line. No app of ours does
  either.

### 323. A line is counted as it is drawn, wherever the layout starts (tb.80)

MuseNote plan V3_3_0_04 (root cause RC470, finding W410), on patches 160 (RC239) and 318. Ours.

- **The cause.** Lines are counted on the score laid out on one line, which nothing draws. (1) That layout's first
  verse was taken for a line's first, which never moves back, though where a layout starts is not where a line does:
  an editor's window counted a measure wider than the score. (2) What a line's first syllables take on it was the
  furthest any of them had moved back: too much where the measure had that room already, too little where two each
  need theirs.
- **The fix.** (1) On that layout alone (`Page::LayOutHorizontally` with `countLines`), its first verse, beginning
  after its first measure, moves back as after a verse far before it. Every layout that is drawn keeps upstream's
  rule. (2) Each first verse takes its own room, shared in one place of a measure, less what the layout has already
  (`AdjustSylSpacingFunctor::RecordSylRooms`, `CastOffLinesFunctor::CalcSylRoom`).
- **What it changes.** The Compose editor's window draws each line as the score does (48 lines were up to 2 px off).
  98.4 % of lines with lyrics are counted exactly (96.3 % before). Of 2,541 songs, 15 break at other measures at a
  page 2100 wide and 24 at 1000, most taking one more; in 612 and 811 notes move on the same lines, by at most 3.0 and
  4.3 px.

### 322. A document frees its facsimile (tb.80)

MuseNote plan V3_3_0_04 (root cause RC466, finding W406). Ours: upstream's develop has the same leak.

- **The cause.** The MEI reader makes the facsimile and the document only points to it: neither a new load nor the
  document's end freed it.
- **The fix.** The document owns it, as it owns its selection pages: freed where it is reset, after its children, and
  when it is destroyed.
- **What it changes.** A file with a facsimile no longer leaves it in memory, with its surfaces and zones, each time
  it is opened.

### 321. A transcription is marked only with its facsimile, and a syllable's zone read where one is linked (tb.80)

MuseNote plan V3_3_0_04 (root cause RC467, finding W407). A port of upstream's facsimile rework: #4497 (1a7b360be,
5dc9b01f5, 1178d2974, 013247b24, b5c53b470), #4517 (472447483) and #4518 (66687c663).

- **The cause.** A syllable with `@facs` was read through its zone in layouts that link none.
- **The fix.** Upstream's: the zone is read where it is linked; a document is a transcription only with its facsimile.
- **What it changes.** A neume MEI whose facsimile has no type opens; it crashed the app.

### 320. A transcription whose facsimile places not every element is read as a score (tb.80)

MuseNote plan V3_3_0_04 (root cause RC464, finding W404), on patch 321. Ours: upstream's develop has the same crash.

- **The cause.** The sync from a facsimile reads the zone of every element it places, which MEI makes optional
  (`@facs`): an element with none was read through NULL.
- **The fix.** Such a document is read as a score, its facsimile kept, with a warning that names the element
  (`SyncFromFacsimileFunctor::Places` says which classes the sync places).
- **What it changes.** These MEI files open; they crashed the app.

### 319. A movement's last line is spaced by the line before it on whichever page (tb.80)

MuseNote plan V3_3_0_04 (root cause RC463, finding W403). Ours: upstream's develop has the same rule within a page.

- **The cause.** A last line takes the smaller of its own spacing estimate and the line before's, which each page's
  layout forgot: a last line that begins a page was spaced from no line before it.
- **The fix.** Each page starts from the estimate of the last line of music before it, whichever page is drawn first.
- **What it changes.** The last line stands alike in tiles, in pages and in one page: it differed in 3,300 of 4,147
  songs (tiles) and 117 (pages).

### 318. Every way of breaking lines counts and estimates a line alike (tb.80)

MuseNote plan V3_3_0_04 (root cause RC459, finding W399). Ours: upstream's develop has the same difference.

- **The cause.** A score laid out by its own breaks (`breaks: encoded`) was cast off without being laid out, so each
  line's spacing was estimated at 1.0; the line layout left out the fork's counts.
- **The fix.** The counts are in one class, `CastOffLinesFunctor`, that every layout uses, and the encoded layout lays
  the score out on one line first (`Doc::LayOutHorizontallyForCastOff`), as the line breaker does.
- **What it changes.** An edited line of the Compose editor is drawn where the score's own layout puts it: it was off
  in 3,713 of 3,791 songs, by at most 74 px.

### 317. The whole layout is restored with the cached horizontal layout (tb.80)

MuseNote plan V3_3_0_04 (root cause RC457, finding W397). A port of upstream #4663, #4675, #4676 and #4653.

- **The cause.** A layout redone from its cache kept some values of the layout before, and lost others.
- **The fix.** Upstream's, with the fork's own cached values (RC225, RC231, RC239, RC240) on its API.
- **What it changes.** In the Compose editor, a score with part names lays out after a zoom as when opened at that
  size.

### 316. The scoreDef's width is reserved when casting off and estimating justification (tb.80)

MuseNote plan V3_3_0_04. A port of upstream #4655, its six commits, as the base of the line breaker's patches here.

- **What it does.** Each line's clefs and keys are counted in the width the line breaker fills and in the spacing
  estimate, encoded and smart breaks included.
- **What stays ours.** The start as the line draws it (patch 152), the first line's labels in the estimate (patch 153)
  and what a line takes beyond its measures.

### 315. A break after the last measure leaves no line; a text division has a line of its own in every layout (tb.80)

MuseNote plan V3_3_0_04 (root causes RC455 and RC458, findings W394 and W398). Ours: upstream's develop has the same
code.

- **The cause.** A break of the score's own opened a line at once, before any measure came; and the encoded and line
  layouts put a text division into the line being filled.
- **The fix.** A break only ends the line before it, and the next measure begins the next. A division takes its own
  line in every layout, as the line breaker gives it.
- **What it changes.** MEI files with a break or a division after their last measure, or a division between measures:
  no blank line at the end, no text drawn over the music. No catalog song has one.

### 314. A line with no measure is no line of music (tb.80)

MuseNote plan V3_3_0_04 (root causes RC456, RC460 and RC465, findings W396, W400 and W405). Ours: upstream's develop
has the same code.

- **The cause.** The spacing estimate, a movement's first and last lines, the system divider and the line that
  condensing keeps whole each read a text division's line as one of music.
- **The fix.** Each passes over it. A system divider stands midway between two lines of music on a page, and none
  beside a division.
- **What it changes.** MEI files with a text division alone.

### 313. Measures held for the next line are placed where a division or a smart break comes after them (tb.80)

MuseNote plan V3_3_0_04 (root cause RC444, findings W393 and W395). Ours: upstream's develop has the same code.

- **The cause.** A measure whose words reach past its barline is held to begin a line with the next. A text division
  was put ahead of it, and a smart break ended the line without it.
- **The fix.** The measures held end the line before where they fit it, and else begin the next; a smart break is
  judged on the line it ends; what the score holds before a division is written before it.
- **What it changes.** MEI files with a text division, and layouts with smart breaks. No app of ours uses those.

### 307. A line a smart break or a text division ends is ended, and the next begun, as every line (tb.80)

MuseNote plan V3_3_0_04 (root causes RC452 and RC454, findings W390 and W392). Ours, on patch 316.

- **The cause.** Those lines were closed and opened outside the line breaker, without their start, the change they end
  with and the room past their last barline.
- **The fix.** One function ends a line (`CountLineEnd`), and the next line's first measure begins it.
- **What it changes.** With smart breaks, no line holds a measure more than fits (14 of 88 test layouts); after a text
  division a line holds as many as fit (62 of 100). No catalog song has a division, and no app of ours uses smart
  breaks.

### 306. The first line is counted from the score's first measure, its labels once (tb.80)

MuseNote plan V3_3_0_04 (root cause RC453, finding W391). Ours, on patch 316.

- **The cause.** The first line's labels were counted twice, in its shift and in its start.
- **The fix.** It is counted from its first measure, as every later line is from its own.
- **What it changes.** Beside a long part name, what overhangs the first measure's barline has its room (A Man Without
  Love's "GUITAR" was cut at the page's edge at the largest size). At the default size no song changes.

### 305. No line is closed that holds no measure (tb.80)

MuseNote plan V3_3_0_04 (root cause RC448, finding W386). Ours: upstream's develop has the same code.

- **The cause.** With smart breaks, held measures that did not fit the line a break had opened began another, and the
  first was closed holding none; a score that begins with a break could begin so too.
- **The fix.** A line is closed only where it holds a measure; what waits begins the line that stands open.
- **What it changes.** No blank line: 114 of 720 test layouts with smart breaks, and scores that begin with a line
  break (300 of 896). One catalog song begins so (The Imperial March), laid out as before.

### 304. A system break waits behind the elements that wait for a line (tb.80)

MuseNote plan V3_3_0_04 (root cause RC444, finding W381). Ours: upstream's develop has the same code.

- **The cause.** A break was put into the line at once, while measures held to begin a line with the next waited
  behind it.
- **The fix.** While elements wait, the break waits after them.
- **What it changes.** The MEI and Humdrum exports write a score's line breaks where the score has them: they were a
  bar early or more in 56 songs. What is drawn does not change.

### 303. Words beside a segno or a coda keep their style in Humdrum (tb.80)

MuseNote plan V3_3_0_04 (root cause RC442, finding W378). Ours.

- **The cause.** The converter emptied the font of a text that held a sign, so the words beside it came back upright.
- **The fix.** The style is written wherever the text holds words, as the MEI gives it; a sign sets none.
- **What it changes.** 35 directions in 35 songs ("To Coda" with its sign) keep their italic after a Humdrum round
  trip.

### 302. Words with a justify alone are aligned by it (tb.80)

MuseNote plan V3_3_0_04 (root cause RC439, finding W375). Ours: upstream's develop has the same code.

- **The cause.** The reader read a direction's `halign` and never its `justify`, which MusicXML gives as its value
  where there is no `halign`.
- **The fix.** `MusicXmlInput::HalignOf` reads both, for words, rehearsal marks and credits.
- **What it changes.** 118 words of the corpus stand where their file justifies them, right or center.

### 301. A jump's words end at their bar's right barline, and no other direction's do (tb.80)

MuseNote plan V3_3_0_04 (root cause RC426, findings W362 and W379). Ours: upstream's develop has the same code.

- **The cause.** The words of every direction with a `<sound>` that sets no dynamics and no tempo were right-aligned:
  a jump's, but a coda's and a segno's too, and those with an empty sound.
- **The fix.** Only a jump's words are (D.C., D.S., To Coda, Fine), as a jump instruction aligns with its bar's right
  barline: where they stand after all of the bar's music in every part, or after its last note or rest has started
  with nothing starting between. A file's own alignment stands.
- **What it changes.** "Coda" headings stand from where the coda starts (26 directions in 25 songs were drawn over the
  bar before), and 13 jump instructions in 11 songs end at their barline, not over the next bar.

### 300. The shift a mark is drawn by is written and read in Humdrum (tb.80)

MuseNote plan V3_3_0_04 (root cause RC425, finding W361), with patch 265. Ours: a convention of this fork.

- **The cause.** Humdrum's layout has no key for a shift in time.
- **The fix.** MEI's `@to`, `@startto` and `@endto` are written as `to=`, `startto=` and `endto=`, and read back.
- **What it changes.** A Humdrum copy draws its words, signs, dynamics, wedges and tempos where the score does (262
  words in 92 songs, 25 signs in 18). A reader that does not know the keys draws them at their time.

### 299. An empty encoding date gives no date (tb.80)

MuseNote plan V3_3_0_04 (root cause RC424, finding W360). Ours: upstream's develop has the same code.

- **The cause.** An empty `<encoding-date>` became `isodate=""`, which MEI does not allow.
- **The fix.** The reader writes the date only where there is one.
- **What it changes.** One song's MEI is valid (Ne Me Quitte Pas).

### 298. An ending's number of spaces alone is none (tb.80)

MuseNote plan V3_3_0_04 (root cause RC417, finding W353). Ours.

- **The cause.** MusicXML's blank number, one or more spaces, became `@n=" "`, which MEI does not allow.
- **The fix.** The reader takes it as none, as an empty one.
- **What it changes.** 8 endings in 6 songs, and every unnumbered ending of MuseNote's MusicXML export read back.

### 297. An ending's printed text is written and read in Humdrum (tb.80)

MuseNote plan V3_3_0_04 (root cause RC414, finding W350), with patch 293. Ours.

- **The cause.** The converter wrote an ending's `@n` alone.
- **The fix.** Its `@label` is written as `pop=` on its label's layout, beside `t=` for the number, and read back.
- **What it changes.** 20 endings in 9 songs keep the text their page prints after a Humdrum round trip.

### 296. A mark placed below is written below in Humdrum (tb.80)

MuseNote plan V3_3_0_04 (root cause RC413, finding W349). Ours.

- **The cause.** The converter wrote a direction's or a repeat mark's place only where it is above, below being the
  default of Humdrum's layout; Verovio's reader places a text with no place above.
- **The fix.** `b:` is written, as for a rehearsal mark and a tempo.
- **What it changes.** 111 marks in 71 songs stay below the staff after a Humdrum round trip.

### 295. An ending's label is drawn before its number (tb.80)

MuseNote plan V3_3_0_04 (root cause RC409, finding W345). A port of upstream 57f56d0da, for patch 293.

### 294. A segno or a coda that only a sound gives is marked (tb.80)

MuseNote plan V3_3_0_04 (root cause RC412, finding W348). Ours.

- **The cause.** Such a target lived in the order the MusicXML reader writes, and the MEI held no mark of it.
- **The fix.** It is a `<dir>` of its kind with its label and nothing to draw, as a jump that a sound alone gives is
  (RC41).
- **What it changes.** After an edit to a jump mark, and from an ABC or a Humdrum copy, the song's D.S. or To Coda
  finds its target.

### 293. An ending keeps its number and its printed text at its stop (tb.80)

MuseNote plan V3_3_0_04 (root cause RC409, finding W345). Ours: upstream's develop has the same code.

- **The cause.** The stop's information replaced the start's, and its text is empty.
- **The fix.** The stop sets how the bracket ends. `@n` is the number, and the printed text, where it differs,
  `@label`.
- **What it changes.** 21 endings in 10 files show the text their page prints (El Condor Pasa's second ending "2", not
  "1").

### 292. A mark keeps its margin from a slur or a tie on every side (tb.80)

MuseNote plan V3_3_0_04 (root cause RC407, finding W342). Ours: upstream's develop has the same code.

- **The cause.** Four of the "clear" checks of `BoundingBox::Intersects(curve)` put the margin on the wrong side.
- **The fix.** They keep it as the space from the curve, as their mirrors do.
- **What it changes.** 11 marks in 5 songs no longer touch a slur.

### 291. A chord symbol stands over its own staff (tb.80)

MuseNote plan V3_3_0_04 (root cause RC408, finding W343). Ours: upstream's develop has the same code.

- **The cause.** A `<harmony>` took the staff of the next note read, and none after its part's last note.
- **The fix.** It takes its own `<staff>`, or where it names none its part's first.
- **What it changes.** 29 of 170,330 chord symbols of the corpus, 28 of them moved into their staff's line of chords.

### 290. A mark moved past another is checked again against those before it (tb.80)

MuseNote plan V3_3_0_04 (root cause RC406, findings W341 and W344). Ours: upstream's develop has the same code.

- **The cause.** `FloatingPositioner::CalcDrawingYRel` stacked a mark in one pass, so one moved past a later mark
  could be left on an earlier one it had been clear of.
- **The fix.** The pass runs again until the mark meets none of them.
- **What it changes.** Words drawn over one another in Skater's Waltz and Africa.

### 269. A vertical group is aligned only where it lands on nothing (tb.80)

MuseNote plan V3_3_0_04 (root cause RC405, finding W340). Ours: upstream's develop has the same code.

- **The cause.** `AdjustFloatingPositionerGrpsFunctor` moved each member of a group to the group's furthest height,
  without asking what stands there.
- **The fix.** A member is moved only where its drawn extent meets no other mark's, again until none moves.
- **What it changes.** Words and chord names written side by side no longer run into one another (Blue on Blue,
  Rhinestone Cowboy v2, My Funny Valentine).

### 268. A jump that only its sound gives is kept in Humdrum (tb.80)

MuseNote plan V3_3_0_04 (root cause RC404, finding W339). Ours: a convention of this fork.

- **The cause.** The converter wrote a direction only as its words: one with none was dropped without a word.
- **The fix.** It is written as an empty text with its type and label, and the reader keeps a typed text with no words
  as such a direction. Upstream's reader drops it.
- **What it changes.** 9 songs keep their jump after a Humdrum round trip (Clair v2, Lady v2).

### 267. A whole-bar rest's bar reads its directions as any other bar, from Humdrum (tb.80)

MuseNote plan V3_3_0_04 (root cause RC403, finding W338). Ours, on patch 135.

- **The cause.** Such a bar read the directions of every token of the layer, interpretations included.
- **The fix.** It reads them from the tokens any other bar does.
- **What it changes.** In 15 songs an ending's number is no longer drawn twice after a Humdrum round trip.

### 266. A sign after all of its bar's music marks the next bar's start, worked out from the marks too (tb.80)

MuseNote plan V3_3_0_04 (root cause RC281, finding W335): patch 258's rule in `MarksOf` (`expansionmap.cpp`), which
works the order out from a score's marks alone. Ours.

- **What it changes.** After an edit to a jump mark, and from ABC, Humdrum and an MEI with no `<expansion>`, a D.S.
  lands where the MusicXML reader has it land.

### 265. An offset for the look alone moves the drawing, not the time (tb.80)

MuseNote plan V3_3_0_04 (root cause RC385, finding W335). Ours: upstream's develop adds the offset to the time.

- **The cause.** MusicXML's `<offset>` moves a direction's sound only with `sound="yes"`, and its appearance
  otherwise.
- **The fix.** The reader writes the time as `@tstamp` and a visual offset as MEI's `@to`, which the engine reads,
  writes and draws, held within the mark's own bar.
- **What it changes.** 361 directions in 115 songs have their own time in the MEI; they are drawn as before, except
  where the file places the mark itself or the offset would take it out of its bar.

### 264. No vertical group draws two marks on one spot (tb.80)

MuseNote plan V3_3_0_04 (root cause RC376, finding W307). Ours: upstream's develop groups by height alone.

- **The cause.** The MusicXML reader groups pedals, words, dynamics and wedges by their height (`@vgrp`), and the
  engine aligns a group's members at one height.
- **The fix.** A pedal's group is its own pedal's, by its function and height; of two words, dynamics or wedges of one
  group that meet on a staff, the earlier is left out (`KeepGroupsApart`).
- **What it changes.** A damper and a sostenuto held together are drawn at two heights.

### 263. The drawing pedal style is resolved in PreparePedalsFunctor (tb.80)

MuseNote plan V3_3_0_04 (root cause RC374, findings W304 and W305). A port of upstream 44c7e3b76 (#4613), with patch
257's reset of a pedal's drawing values kept. Not taken: #4613's f37775ccf, which lets the `pedalStyle` option name
"pedline"; no app of ours sets that option.

- **The cause.** The pedal's style was read from the system's drawing scoreDef, which is not set while the document is
  prepared; and a pedal line started after the width of "Ped." whatever sign is drawn.
- **What it changes.** MEI files whose pedal style stands on a scoreDef or a staffDef; a line starts after its own
  sign.

### 262. A direction's type and label are written in Humdrum (tb.80)

MuseNote plan V3_3_0_04 (root cause RC379, finding W271). Ours; upstream's reader reads both keys.

- **The cause.** The converter wrote a `<dir>`'s words and neither its `@type` (a jump's function and the times it is
  taken) nor its `@label`.
- **The fix.** `type=` and `pop=`.
- **What it changes.** A jump's words are a jump again after a Humdrum round trip, in the editor and in the exports.

### 261. A segno, a coda and a jump come back from Humdrum as the repeat marks they are (tb.80)

MuseNote plan V3_3_0_04 (root causes RC310 and RC401, findings W271 and W336). Ours: a convention of this fork
(`func=`).

- **The cause.** The converter wrote a `<repeatMark>` as a text, and the reader made a `<dir>` of it; and it wrote a
  music-font run's characters as they are, which a reader draws in the text font.
- **The fix.** The text carries the mark's function (`func=`), and one that does is read back as that `<repeatMark>`.
  A music-font run's coda and segno are written as `[coda]` and `[segno]`.
- **What it changes.** 471 songs keep their jump signs after a Humdrum round trip. A file with no `func=` reads as
  upstream reads it.

### 260. A hyphen or a line is drawn through the bars sung after it, cut where the play leaves (tb.80)

MuseNote plan V3_3_0_04 (root cause RC306, finding W267). Ours: upstream's develop follows the written order.

- **The cause.** `PrepareLyricsFunctor` joined a syllable to the next of its verse in the written order.
- **The fix.** `ExpansionMap::Expand` is split into its walk and its copy, and the lyrics ask the same walk what is
  played after a bar. Where the next syllable is reached only through a jump, the hyphen or the extender is drawn as
  at a system break.
- **What it changes.** No hyphen over bars the verse skips (Non, je ne regrette rien, verse 2).

### 259. The word "Coda" in the bar of a D.S. or D.C. is that jump's print (tb.80)

MuseNote plan V3_3_0_04 (root cause RC282, finding W247). Ours.

- **The cause.** RC80's rule took a sign and the words "al Coda" there as the jump's, and the word "Coda" alone as a
  target.
- **The fix.** Words that name a coda in such a bar are the jump's.
- **What it changes.** 3 bars of the catalog; no song's order of play.

### 258. A segno or coda after all of its bar's music marks the next bar's start (tb.80)

MuseNote plan V3_3_0_04 (root cause RC281, finding W246). Ours: upstream's develop has the same code.

- **The cause.** The MusicXML reader gave a target to the bar it is written in, wherever it stands in it.
- **The fix.** One that stands after the last note of every voice is the next bar's. A jump stays its own bar's.
- **What it changes.** The D.S. of Beautiful, Hero and Every Little Thing She Does Is Magic v2 lands on the bar after
  the sign, not one early.

**Gate of tb.80** (tb.79 against tb.80, 2026-12-21): one combined run on the tag's tree (2026-12-21 01:32 to 08:51, scratch `gates80m`). Native: 990 of 990 cases in Release
(299,020 assertions; tb.80's 159 alone pass; 0 leaks); under ASan with UBSan 989 of 989, no report. Parity, 27,161
outputs: what plays changes in 7 songs, each on its patch's list (258: Beautiful, Every Little Thing She Does Is Magic
and its v2, Everybody Hurts, Hero; 265: All By Myself; 293: Here I Am Lord); the MEI of 302 songs and of 19 ABC scores
(304's line breaks), and the drawing of 1,252, say something else, each traced to its patch by the library of every step
in build order; 2,544 more drawings differ by the ids of their systems alone, which the layout makes. No note, chord or
rest takes another id (11,766 MEIs, `tool/parity/ids_kept.py`); seeded ids the same on a fresh thread, 3,818 of 3,818;
4,212 inputs read back from their MEI as they were. No empty attribute (tb.79: 33), and no vertical group that draws
two marks on one spot (tb.79: 61). Every corpus input under ASan and UBSan: tb.79's 13 reports (W265, tb.81), no exit
code other than the plain run's in 16,068. The export gate on the corpus (3,768) and the live songs (2,541): exit 0,
no export failed, no mark moved; every difference from tb.79 traced to a patch or to the format. Leaks: every song
(3,659) and every Humdrum read-back (3,768), 0. The frozen readers' objects and ids the same (79 MEIs place a line
break otherwise, 304's writer). MuseSync's 24 starters, the render history (0 boxes moved), the reader's switch (0
song-widths drawn otherwise than loaded), the lyric gate (0 songs worse), the taps (0 broken), the locator (0
failures) and the engine's messages (none new): as on tb.79 but for the patches' own changes.

**Copies saved before tb.80** (AGENTS.md, "Saved copies"). The MEI that tb.77, the engine of MuseNote 3.2.0, writes of
4,147 songs was read by tb.77 and by tb.80: the timemap, the order of bars and the MIDI are the same in every one, and
the notes are drawn as the songs' own are, mark for mark but 3 words in 3 songs (Candle In The Wind and its v2; Girl,
You'll Be a Woman Soon): the copy keeps its old vertical group (264), and 269 keeps a member off the mark it would land
on, so the word stands a little higher; nothing overlaps. No copy needs a repair for these patches
(MuseNote repairs its own To Coda's music-font run, RC402). What a reader writes otherwise since (258, 259, 264, 265,
291, 293, 294, 298, 299, 301 and 302; from Humdrum 261, 262, 267, 268, 297 and 300) does not reach a copy saved before:
it holds what the reader gave then, not what the file said. 7 songs' copies play as before and not as their originals
do now (258: Beautiful, Every Little Thing She Does Is Magic and its v2, Everybody Hurts, Hero; 265: All By Myself; 293:
Here I Am Lord), and 126 draw a direction, an ending, a tempo or a rehearsal mark as before.

### 257. Each pedal line is drawn to its own end, through its changes (tb.79)

MuseNote plan V3_3_0_02, Amendment 1 (root causes RC370, RC371 and RC372, findings W300, W301 and W302); upstream #4627
(fb76b9d86 and e1f1ff93c, develop), ported by hand in 6.2.0's terms (upstream's later pedal-style rework, around which
the two commits were written, is not taken), with one point of ours. `PreparePedalsFunctor::VisitMeasureEnd` paired each
pedal line's start with the first end on its staff still in its list, and erased both: it took no account of `@func`, so
a damper line and a sostenuto line held together were each drawn to the other's lift (RC370); it took a change (a
bounce) only as the end of the line before it, so the line after a change was never drawn (RC371); and a down took an
end from anywhere in the list, one before it in time too, so after a change the next line paired with the stop left
over, was dropped with "pedal ... is ignored, since start ... does not occur temporally before end", and left its own
stop over for the line after it: every later line on the staff was lost (RC372). The pairing is now a state machine per
staff and function, in the document's order: a down starts a segment; a change ends it and starts the next, joined to
it; an up ends it; an end never pairs with a start after it; a pedal with its own end (`@endid`, `@tstamp2`) is left
alone; a pedal with no `@staff` is its start's staff's. When no `@vgrp` is encoded, a chain's segments share one drawing
group and are not pushed apart, so a line stays on one baseline. A line is drawn as one polyline, with an inverted-V
notch at a change; in "pedline" form a change draws no "* Ped." in the middle of the line. The joints are reset when a
document is prepared again (`ResetDataFunctor::VisitPedal`, upstream's). A transposed load prepares its document twice
and is drawn as a load prepared once (the case for root cause RC375, finding W306); its second preparation makes the
same joints again, and no path of the fork prepares a document again with other pedals (the engine's editor is not
built: `Toolkit::SetViewAndEditor` creates it only without Humdrum), so no case can show the joints' reset itself.
Ours, credited: the damper is one pedal whether its `@func` is omitted or "sustain", as patch
255 plays it; upstream keys the written word, so there a "sustain" down and a bare up are two pedals, and the line is
never drawn. The fork's choices kept: the line reads its pedal's own `@form` and the symbol and the pairing the form
resolved from the options (6.2.0's split); a "pedline" line starts after the width of the "Ped." glyph, whatever the
pedal's glyph. In the catalog only Love (Yiruma) has pedal lines: each of its 21 is drawn as one polyline covering what
its five rectangles covered, unit for unit, in the same box. The copies the app keeps (edited copies, compositions,
received shares: the MEI of the engine that read them) saved before tb.79 from a MusicXML sostenuto hold its change and
its release with no `@func`: drawn, the sostenuto's line has no end of its own and is not drawn, and its change starts a
damper's line to the release; V3_3_0_03 gives them their pedal at their first read
(`ScoreLibraryService.getScoreContent`), by patch 256's rule.

### 256. A MusicXML pedal's change and stop are the pedal's they act on (tb.79)

MuseNote plan V3_3_0_02, Amendment 1 (root cause RC369, finding W299); ours. The MusicXML reader gave a function only to
the pedal a `<pedal type="sostenuto">` starts: its change and its stop were the damper's, so a change drawn as signs
read "* Ped.", and with patch 255 the sostenuto would never be lifted. Upstream's develop has the fault. The reader
keeps the function of each pedal held under its MusicXML `number` (1 when it has none): a change or a stop takes it, and
a stop ends it; a part's held pedals end with the part. Limits: two pedals held under one number (none given), a stop
lifts the one pressed last. No song of the catalog has a sostenuto, a soft pedal or a pedal change. The copies the app
keeps (edited copies, compositions, received shares: the MEI of the engine that read them) saved before tb.79 from a
MusicXML sostenuto hold its change and its release with no `@func`, as this reader wrote them before; V3_3_0_03 gives
them their pedal at their first read (`ScoreLibraryService.getScoreContent`), by this rule.

### 255. An MEI pedal is played on its function's own controller (tb.79)

MuseNote plan V3_3_0_02, Amendment 1 (root cause RC368, finding W298); upstream 985dbf83b (develop), ported (the fork
has no `MIDIBuilder`). `GenerateMIDIFunctor::VisitPedal` played every pedal on controller 64 (its "todo: check pedal
@func"): a sostenuto or a soft pedal was heard as the damper. An omitted function or "sustain" plays 64, "sostenuto" 66,
"soft" 67, and any other ("silent") sends nothing. The damper's events are byte for byte as before. FluidSynth has no
soft pedal: 67 is heard as nothing, where it was heard as the damper. The copies the app keeps (edited copies,
compositions, received shares: the MEI of the engine that read them) saved before tb.79 from a MusicXML sostenuto hold
its change and its release with no `@func`: played, the sostenuto is lifted only when the song ends or stops, and its
change presses the damper until the release; V3_3_0_03 gives them their pedal at their first read
(`ScoreLibraryService.getScoreContent`), by patch 256's rule.

### 224. An MEI line width given as a word is written as that word (tb.79)

MuseNote plan V3_3_0_02 (root cause RC325, finding W276); upstream 790b10996 (develop), cherry-picked.
`Att::LinewidthToStr` assigned a `data_LINEWIDTHTERM` to the string it returns, so the enum's value became one
character: `@lwidth="medium"` on an octave line, a bracket span or a glissando was written `&#02;`, and read back as
"0vu", a line drawn as a hairline. MuseNote loads the engine's own MEI again (a transposition), so a user's MEI file
lost its widths there. The word is written. No song of the corpus gives a width as a word.

### 223. A MusicXML drum note with an empty `<unpitched/>` is given no place (tb.79)

MuseNote plan V3_3_0_02 (root cause RC324, finding W275); upstream 39ce17e24 (develop), cherry-picked.
`ReadMusicXmlNote` placed an unpitched note by its `display-step` and `display-octave` without asking whether it had
them: an empty `<unpitched/>` gave no step, a loc of −31 (drawn 31 steps under the staff's bottom line) and a warning.
It is placed only with a `display-step`. A rest's `display-step` was already checked, the only other such reader.

### 222. A MusicXML pedal line broken off and taken up again makes no pedal, and keeps every id (tb.79)

MuseNote plan V3_3_0_02 (root cause RC323, finding W274). Upstream 07f3d27d8 (develop), cherry-picked:
`ReadMusicXmlDirection` built a pedal for every `<pedal type>` but "continue", whatever direction
`ConvertPedalTypeToDir` gave: "discontinue" made a pedal with no `@dir` (not drawn, not heard, kept in the MEI) and a
warning; a pedal is now built only with a direction, and "discontinue" asks for none. And ours (0f0b51b),
crediting it: "resume", which takes the line up again, is passed over as "discontinue" is (upstream's develop still
builds a pedal of no direction for it, and warns); and a pedal tb.77 built and this does not still takes the id it took
(`Object::GenerateHashID`, as patch 188's typeless rest does), so every id after it is the one each load gave before (a
take names its notes by id). A "continue", which never built one, takes none.

### 221. MusicXML lyric numbers that are no integers are verses of their own (tb.79)

MuseNote plan V3_3_0_02 (root cause RC322, finding W273); upstream 0fa5c3a6b (develop), cherry-picked.
`ReadMusicXmlNote` read a lyric's `number`, an NMTOKEN, as an integer: Sibelius's "part1verse1" and "part1verse2" both
read as 0, made 1, so a song's verses were one verse, drawn over each other. A number that is not an integer takes the
next free verse number of its part, first seen first; integer numbers are read as before. No id moves (a song numbered
so builds the same objects as one numbered 1, 2). Limits, upstream's: a part whose first lyric is its second verse
numbers its verses the other way round, and a part that mixes integer and token numbers can give two verses one
number. The frozen 6.2.0 reader (patch 129) keeps the fault, by its rule.

**Gate of tb.79** (patches 221 to 224 and, by the plan's Amendment 1, 255 to 257, MuseNote plan V3_3_0_02, on tb.78;
221 to 224 built and gated on tb.77 first, 2026-12-06, then all seven on tb.78, gated with it in one run, 2026-12-08).
First, on tb.77, the four. Native: the suite, 748 cases (262,856 assertions), and under ASan,
integer-divide-by-zero, signed-integer-overflow and float-cast-overflow 747 (262,839), no report; `leaks --atExit` on
the tb.79 cases: none; `log_format_audit`: 0 of 301 sources. `test_tb79_upstream_round_three_engine.cpp`'s 7 cases on
tb.77: 6 fail for their own causes, 1 keeps what it does (a pedal's start, change and stop). Each of 8 breaks (each
part of each patch undone in turn) fails its case: 221, 2 (the number read as an integer again, 2 cases; no count of
its own for each part, 1); 222, 4 (upstream's pedal of no direction built again, 2 cases; ours: "resume" read again, a
pedal not built taking no id, a "continue" taking one, 1 each); 223, 1; 224, 1. Parity against tb.77, on its run's
inputs: 26,951 outputs, 0 differ; seeded ids on a fresh thread: 3,788 of 3,788 scores deterministic; read back from
their MEI as they were, each id once: 4,182 of 4,182 inputs. The frozen 6.2.0 readers: 194 ABC and 3,768 MusicXML
inputs, each MEI and status the same. MuseSync's 24 starters: each hash the same.
The export gate (MuseNote's export code, tb.77 then tb.79 back to back): 3,532 corpus and 2,360 live songs, no
mark moved, the same 6 exports refused, no song-aspect worse; every exported score the same, ids and isodate set aside.
Then, on tb.78, the seven, each a step of its own on tb.78's tree (the tree gated is the tree committed).
`test_tb79_upstream_round_three_engine.cpp`'s 23 cases on tb.78: 18 fail for their own causes and RC375's by the lines
tb.78 draws (rectangles, and none after a change); 4 keep what it does (a pedal's start, change and stop; a MusicXML
damper with a change played on 64 alone; a stop with no pedal held in its part is the damper's; a "sustain" down and a
bare up are one line). Each of 15 breaks of 255 to 257 (each part undone in turn) fails its case: 255, 2 (every pedal
on 64; a "silent" one on 64); 256, 3 (in full; its number; its part's end); 257, 10 (the function out of the key; a
change that starts no segment; an end kept for a later start; a pedal with its own end paired; a pedal with no `@staff`
given no staff; the notch; the "pedline" symbol at a change; the chain's shared drawing group; its segments stacked
apart; "sustain" a pedal of its own). RC375's case (a load transposed by a unison, so prepared twice, draws every pedal
line as a load prepared once) fails when the second preparation pairs no pedal; the joints' reset alone fails none
(§257). The gate, tb.77 against tb.78 and tb.79 in one run (tb.78's gate): the suite 830 (265,410 assertions), and
under ASan and UBSan 829 (265,393), no report; parity, 26,951 outputs: against tb.78 one differs, Love (Yiruma)'s SVG,
its 21 pedal lines each one polyline with the ink, area for area, and the box of its five rectangles, the page outside
them the same byte for byte; seeded ids 3,788 of 3,788 the same on a fresh thread, every input read back from its MEI
(4,182); every corpus input under ASan and UBSan, tb.78's 13 reports, the same but one line moved by 257's lines
(`view_control.cpp:2177` is `:2222`); every song (3,659) and every corpus song's Humdrum export read back (3,768) under
`leaks --atExit`: none leaks; the frozen readers, MuseSync's 24 starters, the render history, the reader's switch, the
lyric gate, the taps and the locator: as on tb.78; the export gate (the same export code; 3,768 corpus and 2,541 live
songs exported, none failed): every number tb.78's, no mark moved, no song-aspect worse, every exported score the same,
ids and isodate set aside. Then RC375's case, added after the gate (with it, the cases read the engine's log after each
call, so their "says nothing" checks hear the reader too): the suite 831 (265,453), and under ASan and UBSan 830
(265,436), no report; `leaks --atExit` on the tb.79 cases: none; `log_format_audit`: 0 of 301 sources.

### 254. A staff or voice number past SHRT_MAX reads as none (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC367, finding W253). Ours: upstream's develop has the same code.

- **The cause.** musicxml2hum keeps an event's staff and voice number (`MxmlEvent::m_staff`, `m_voice`) in a
  `short`, and `MxmlEvent::parseEvent()` cast the whole number it reads (`Convert::readInt()`, RC291) into it: a
  number past `SHRT_MAX` was taken for another. `<staff>65538</staff>` was staff 2; 100000 was -31072, looked up
  before its part's tables (the process ended); 1000000 was staff 16960, a part of that many staves, read and laid
  out in minutes.
- **The fix.** The event keeps both in an `int`, and a staff or voice number past `SHRT_MAX` is none, as one past an
  int is (as `<staff>x</staff>` is read): a part has a place for at most as many staves as the engine's MusicXML
  reader takes for one (patch 251's bound), and a staff for as many voices. A source scan keeps humlib's `short`s to
  a network port and `SonorityNoteData`'s pitch.
- **What it changes.** A MusicXML file loaded through Humdrum whose event names a staff or a voice past 32767: read as
  one that names none. The engine's own MusicXML reader is unchanged.

### 253. A staff with no note in a bar keeps its hidden rest (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC364, finding W295). Ours: upstream's develop has the same code.

- **The cause.** musicxml2hum fills each staff and voice that has no event in a bar with a hidden rest
  (`MxmlMeasure::checkForDummyRests()`, `MxmlEvent::makeDummyRest()`), and gave the rest voice 1's number.
  `MxmlEvent::getStaffIndex()` finds an event's staff by its voice in the part's voice mapping, so the rest went to
  voice 1's staff, over that staff's notes: a bar with only a `<forward>` on the second staff lost the first staff's
  note, and a bar with nothing there broke the bar's rhythm ("Inconsistent rhythm analysis").
- **The fix.** The hidden rest has no voice number: it stands on the staff it is made for (patch 250's rule for an
  event with no voice).
- **What it changes.** A MusicXML file loaded through Humdrum with a bar where a staff has no note: that staff's hidden
  rest fills it, and the other staves keep their notes.

### 252. An attribute for a staff the part does not have is passed over (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC363, finding W294). Ours: upstream's develop has the same code.

- **The cause.** Each attribute writer of musicxml2hum (`insertPartClefs()`, `insertPartKeySigs()`,
  `insertPartKeyDesignations()`, `insertPartTimeSigs()`, `insertPartTranspositions()`, `insertPartMensurations()`,
  `insertPartOttavas()`) wrote its token at `part[staffnum]`, the staff the attribute's number names, unchecked: a
  number past the part's staves, or 0 (index -1), wrote outside the grid's part, and the process ended
  (AddressSanitizer: a heap-buffer-overflow).
- **The fix.** Each writes through one checked writer, `Tool_musicxml2hum::setStaffToken()`, which passes a token for
  a staff the part does not have over, with a warning, and frees it. An octave line for such a staff is passed over
  before `convertOttavaToHumdrum()` keeps it as that staff's last. A source scan keeps every attribute write in the
  writer.
- **What it changes.** A MusicXML file loaded through Humdrum with an attribute for a staff its part does not have:
  read, the attribute passed over with a warning.

### 251. A part has every staff its <staves> declares (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC362, finding W294). Ours: upstream's develop has the same code.

- **The cause.** musicxml2hum counts a part's staves from its events (`MxmlPart::receiveStaffNumberFromChild()`),
  never from `<staves>`: a staff the part declares that holds no note had no spine, and its clef (or key, meter,
  transposition) went to a staff the grid did not have (`insertPartClefs()`): the process ended.
- **The fix.** A part's `<attributes>` report its `<staves>` count as a staff with no voice: the part has every staff
  it declares. The count is taken as the engine's MusicXML reader takes one, from 1 to `SHRT_MAX`: each slice of the
  converter's grid keeps a place for every staff of its part, and a count of millions took gigabytes.
- **What it changes.** A MusicXML file loaded through Humdrum that declares a staff with no note: the staff is read,
  empty, in its clef (its hidden rest kept on it by patch 253: without 253 such a file read as an empty score).

### 250. An event with no voice keeps its own staff, and a note with none counts it (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC339, finding W283). Ours: upstream's develop has the same code.

- **The cause.** musicxml2hum (humlib's MusicXML to Humdrum, the engine's `musicxml-hum` input) finds the staff of a
  voice in its part's voice table (`getVoiceMapping()`), by the event's voice number, in `MxmlEvent::getStaffIndex()`
  and `getCrossStaffOffset()`. An event with no `<voice>` (every `<attributes>`, a direction or a note with none) has
  the number -1 and was looked up before the table's start: every file loaded this way read out of bounds
  (AddressSanitizer: a heap-buffer-overflow 8 bytes before the table), and such an event took what lay there for its
  staff. And `MxmlEvent::parseEvent()` reported a note's staff to its part only when the note had a voice: a staff that
  held only notes with none was not counted (`getStaffCount()`), and its clef was put on a staff the grid did not have
  (`insertPartClefs()`): the process ended.
- **The fix.** A voice number below 1 is not looked up (MxmlPart's own lookups refuse it too): the event keeps its own
  staff. A note or rest reports its staff with a voice or not; its part keeps a voice in a staff's voices only when
  there is one (`trackStaffVoices()`, as before).
- **What it changes.** A MusicXML file loaded through Humdrum: an event with no voice stands on its own staff, and a
  staff that holds only notes with no voice is its part's. The engine's own MusicXML reader is unchanged.

### 249. A file's text is given to a path as its variable (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC356, finding W289). Ours: upstream's develop looks a part up with
no path since 4b7a16dc2 (2026-11-20), and pastes a volta's number and the SVG output's id as 6.2.0 did.

- **The cause.** A file's text was pasted between the quotes of a path (XPath) the engine selects nodes by: a MusicXML
  part's id (`/score-partwise/part[@id='%s']`, and its first measure) and a volta's number
  (`following::ending[@number='%s']`), in both MusicXML readers, and an element's id in the SVG output
  (`SvgDeviceContext::ResumeGraphic`, `//g[@id="..."]`: how the group of a slur, a tie, a hairpin, an octave or pedal
  line or another spanning element is found again in the system it starts in). A text that held the path's quote (an
  apostrophe in a MusicXML id or number; a double quote in an element's id), or that was cut at 2,047 bytes (RC355),
  made a path that does not parse; pugixml threw, and nothing caught it (the C wrapper catches nothing): the process
  ended.
- **The fix.** Each text is given to its path as the path's variable (`$value`, `$id`; `SelectWithValue` in the
  readers), which holds any text. The frozen reader (`iomusxml620.cpp`) takes this by its rule ("MuseNote patch 249":
  it keeps an input from ending the process; for every text 6.2.0 read, the same node). The two paths left that are
  built from a value add a number (a beam's), in both readers.
- **What it changes.** Such files open, and such elements are drawn in their own group. For every other file the same
  node is selected: no output changes.

### 248. A string is formatted whole, at any length (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC355, finding W288). Ours: upstream's develop formats with
`std::format` since 6e9ab79a9 (2026-12-01), at any length.

- **The cause.** `StringFormat` and `StringFormatVariable` (which the log's functions format through) each wrote into
  `STRING_FORMAT_MAX_LEN` (2,048) bytes and cut all past 2,047. Of a log message: the toolkit logs all the converter
  says in a conversion as one (`LogRedirectStop`), so MuseNote's export gate, counting the converter's warnings, missed
  those past the cut (34 pedal warnings for 42 marks). Of a string built from a file's text: a MusicXML part's id in the
  path the reader looked the part up by, cut inside its quotes, made the path throw (now RC356's, patch 249).
- **The fix.** The length is measured first (`vsnprintf` with no buffer, on a copy of the arguments), and the string
  is formatted whole; `StringFormat` formats through `StringFormatVariable`, one implementation for both. A format
  `vsnprintf` cannot write (an encoding error) is written into the old 2,048 bytes, as before.
- **What it changes.** Messages and strings past 2,047 bytes, whole. No output of the parity set changes.

### 247. A Humdrum text that starts with a music symbol leaves nothing unplaced (tb.78)

MuseNote plan V3_3_0_01's amendment 4 (root cause RC354, finding W287). Ours: upstream's develop has the same code.

- **The cause.** `HumdrumInput::addTextElement` made the `Text` for a text's words before it read them, and placed it
  only where there were words. Of a text that starts with a music symbol (a segno or a coda as MuseNote's export
  writes one, `[coda]`; a tempo's `[quarter] = [half]`; a global text) or holds no words (a staff name that ends in a
  line break), it was neither placed nor freed, at each load. A metronome mark (`[quarter] = 60`) is read another way.
- **The fix.** It is freed where nothing is placed in it. It is still made first, so every id made after it is the one
  it was.
- **What it changes.** Nothing drawn or written: the leak only (with the patch undone, `leaks --atExit` finds tb.78's
  case's 5 texts; with it, none).

### 246. A tempo's metronome sets @mm, @mm.unit and @mm.dots (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC352, finding W286). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** The Humdrum reader read a tempo's metronome (`[quarter] = 100`) as text and a symbol only: it set no
  `@mm`, `@mm.unit` or `@mm.dots`. After a Humdrum round trip MuseNote's MusicXML export wrote no metronome, and a file
  with no `*MM` played on at the tempo before it.
- **The fix.** One function (`setMetronome`) sets them from the text, for every tempo that takes text: the OMD, a
  linked text, a global text, a metronome pattern.
- **What it changes.** The MEI of a Humdrum tempo with a metronome (its three attributes), and the play of one with no
  `*MM`. Drawing is unchanged.

### 245. A multi-measure rest's first bar reads its tempo, its ottava's end and its dynamics (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC351, finding W122). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** The first bar of a multi-measure rest read only its data's directions: a tempo (`*MM`), an ottava's
  end or a dynamic there was lost. A whole-bar rest's bar reads them (patch 135 and `convertMRest()`).
- **The fix.** One reader of a rest bar's contents (`readRestBar`), shared with the whole-bar rest, with the rest's
  dynamics.
- **What it changes.** The MEI of such bars: their tempos, ottava ends and dynamics.

### 244. A group with a name of its own keeps it (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC350, finding W122 with RC311). Ours, and a departure from
upstream: see `UPSTREAM_TRACKING.md`.

- **The cause.** The Humdrum reader gave a group with a name of its own (`*groupN` with `*I""`) a second, the name its
  two staves share, and drew the group with that one; likewise an abbreviation.
- **The fix.** A named group keeps its own name and abbreviation; an unnamed one takes its staves' shared name, as
  before.
- **What it changes.** The labels of named groups whose staves share a name.

### 243. A barline's number is read after all of its equals signs (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC349, finding W268). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** A barline's number was read only right after one `=` (`sscanf("=%d")`): the bar after `==12`, a
  numbered final barline as humlib writes one (the MEI converter with patch 201, and musicxml2hum), had no number in
  the reader, in `HumdrumLine::getBarNumber()` (humbreak) and in myank.
- **The fix.** One reader of a barline's number (`Convert::scanBarNumber`, after all of its equals signs), used by
  all three. A source scan keeps `"=%d"` to that reader.
- **What it changes.** The number of a bar after a numbered double barline.

### 242. A bar that holds more than its rest keeps its own measure (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC348, finding W122). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** The Humdrum reader folded into a multi-measure rest a bar that held more than its rest's length: a
  rest with a fermata, a rest not seen, a meter, a key, a tempo or a final barline before it. What it held was lost.
- **The fix.** Only a rest that says nothing but its length folds (`bareRest`), and a bar that holds anything else read
  with a measure keeps its own (`keepsItsMeasure`). Of the `*>` labels, one in the first spine only (the reader takes a
  section's label from there).
- **What it changes.** Such bars stand alone, with what they hold; with patch 207, a fermata on a multi-measure rest
  comes back on a bar of its own, then a multi-rest one bar shorter.

### 241. A glissando from a tremolo goes to the next note (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC347, finding W122). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** `insertGlissandos` joined a glissando from a tremolo to the tremolo's next stroke, which makes no
  note: the glissando was lost.
- **The fix.** The tokens no note is made of (a suppressed stroke, a tremolo's beam end that starts no beam) are passed
  over.
- **What it changes.** A glissando from a tremolo is drawn.

### 240. A tempo at a bar's start is written before the words before its notes (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC346, finding W269). Ours.

- **The cause.** `Tool_mei2hum::insertTempoLine` put a tempo written at a bar's start between the bar's first notes
  and the layouts (words) before them, and a reader gave those words to the tempo: of two tempos at one time, the first
  one's text was lost.
- **The fix.** The tempo line goes before those layouts (`backOverLayouts`).
- **What it changes.** The Humdrum export of bars that start with a tempo and words.

### 239. Every layout of a barline is searched for a rehearsal mark (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC345, finding W270). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** `checkForGlobalRehearsal` looked for a rehearsal mark among a barline's layouts only up to the first
  that is not one of its own (`!!LO:LB`, a line break): a mark after a line break was lost.
- **The fix.** Every layout of the barline is read.
- **What it changes.** Such marks are drawn.

### 238. A multi-measure rest's marks are written once, on its first bar (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC344, findings W269 and W270). Ours.

- **The cause.** `Tool_mei2hum` writes a multi-measure rest as one measure per bar (`parseMeasure` called once a bar),
  and each took the rest's marks again: a tempo, words or a rehearsal mark came back once a bar, and the rest's own
  `@fermata` on each bar's rest.
- **The fix.** Its marks and its fermata go with the first bar only (`m_laterBarOfRest`).
- **What it changes.** The Humdrum export of multi-measure rests with marks.

### 237. An ornament's other note is the step the score has, in its key (tb.78)

MuseNote plan V3_3_0_01's amendment 3 (root cause RC342, finding W122). Ours.

- **The cause.** `Tool_mei2hum` wrote an ornament's other note as a step it need not be: a trill's and a mordent's a
  whole tone, a delayed turn's none. Read back, the ornament took an accidental the score does not have (a trill on e
  drew f#).
- **The fix.** The ornament is written as a mark, and its letters (`T`/`t`, `M`/`m`, `W`/`w`, a turn's `S`/`s`) are
  chosen once the file is made, by the accidental the reader gives the step above and below the note there
  (`writeOrnamentSteps`).
- **What it changes.** The Humdrum export of trills, mordents and turns.

### 236. No staff overfills a measure that has no meter (tb.78)

MuseNote plan V3_3_0_01's amendment 2 (root cause RC338, finding W282). Ours.

- **The cause.** `Tool_mei2hum` took a measure of a score with no meter for one of length 0: each staff of a measure
  whose staves differ was said to overfill it, with an `!!Error:` line written into the file.
- **The fix.** A staff overfills its measure only where a meter gives the measure a length; a short staff is filled
  and said, as before.
- **What it changes.** The Humdrum export of scores with no meter whose staves differ (none in MuseNote's corpus: 0
  such warnings in tb.77's export).

### 235. An int option's value past an int is out of bounds, named as given (tb.78)

MuseNote plan V3_3_0_01's amendment 2 (root cause RC337, finding W281). Ours.

- **The cause.** `OptionInt::SetValueDbl` cast a double past an `int` to an `int`: undefined (ARM saturated it, and
  the refusal named a value the file never gave).
- **The fix.** Such a value is out of bounds, and the refusal names the file's own value; the option is unchanged.
- **What it changes.** Only such values.

### 234. A !!!verovio: line's number past a double does not end the process (tb.78)

MuseNote plan V3_3_0_01's amendment 2 (root cause RC336, finding W281). Ours.

- **The cause.** A file's `!!!verovio:` line is read with `getMatchDouble()` (`stod`), which throws past a double,
  after the import, where nothing catches it: the process ended.
- **The fix.** `std::strtod()`: past a double it is HUGE_VAL, which the option's bounds refuse; one nearer 0 than any
  double reads as 0.
- **What it changes.** Only such lines.

### 233. The converter reads an element's whole text (tb.78)

MuseNote plan V3_3_0_01's amendment 1 (root cause RC334, finding W279). Ours.

- **The cause.** `Tool_mei2hum` read an element's text with pugixml's `child_value()`, its first piece only, at 16
  places (the title, composer, lyricist, a group's and a staff's label and abbreviation, a bar number, a syllable, a
  tempo, a chord symbol, a dynamic): an element inside lost what it held and what followed it.
- **The fix.** One reader of an element's whole text (`wholeText`), at every place; the fingering, which patch 208
  read whole already, uses it too. A source scan keeps `child_value()` out of the converter.
- **What it changes.** The Humdrum export of such texts (none in MuseNote's corpus).

### 232. A section of mensural staves ends where its longest staff ends (tb.78)

MuseNote plan V3_3_0_01's amendment 1 (root cause RC333, finding W251). Ours.

- **The cause.** `parseStaff_mensural()`'s end was dropped, so a section's mensural staves gave no time back, and a
  second `<section>` was written over the first.
- **The fix.** A section ends where its longest staff ends.
- **What it changes.** The Humdrum export of mensural music in several sections.

### 231. A mensural staff inside a measure is read as mensural (tb.78)

MuseNote plan V3_3_0_01's amendment 1 (root cause RC332, finding W251). Ours.

- **The cause.** Only a staff straight in a `<section>` took the converter's mensural way; one inside a `<measure>`
  went the common way ("Unknown note@dur: brevis"): its notes were lost, and a short one was filled with a `**kern`
  rest.
- **The fix.** A staff whose staffDef is mensural is read as mensural wherever it stands, and filled with its own
  rests.
- **What it changes.** The Humdrum export of measured mensural music.

### 230. An interval past the range of pitches is refused or read as none (tb.78)

MuseNote plan V3_3_0_01's amendment 1, amended in amendment 2 (root cause RC331, finding W278). Ours.

- **The cause.** An interval past the range of pitches was added with no check, past an `int` (undefined; a crash):
  transpose's options (`-o 53687091`, `-d 2147483647`, `-b`, `-k` with `-o`), a `*Tr` or `*ITr`, a MusicXML
  `<transpose>` read through humlib.
- **The fix.** `Convert::isPitchInterval` (26 octaves). Transpose's own options past it refuse the file with the
  reason; a token in the data past it reads as no transposition (patch 220's rule). An impossible interval inside the
  range (`-d 0 -c 3`) keeps upstream's "no transposition".
- **What it changes.** Only such intervals.

### 229. A filter gives the reader's file back and frees its tools on every way out (tb.78)

MuseNote plan V3_3_0_01's amendment 1 (root cause RC330, finding W278). Ours.

- **The cause.** `Tool_filter::run(HumdrumFile&)` lent the reader's file to a set it made and took it back only on
  success: a tool that threw (base40ToKern's octave out of range, a `stoi`) let the set delete the reader's file, which
  the reader deleted again (`transpose -o 50`: SIGSEGV or a trap). The filter's tools leaked when one threw.
- **The fix.** The file is given back on every way out (a guard's destructor), and each tool is held in a
  `std::unique_ptr`.
- **What it changes.** Such files are refused with the tool's reason, and nothing is deleted twice or leaked.

### 228. humlib ends no process; the toolkit refuses the file with the reason (tb.78)

MuseNote plan V3_3_0_01's amendment 1 (root cause RC329, finding W277). Ours.

- **The cause.** humlib ended the process (`exit()`) at 40 places: tools' options and `--help`, myank, cint, autostem's
  stub, MuseData and MEI parse errors, the web reader, a long colour. A file's `!!!filter:` line runs its tools on
  import, so a user's Humdrum file closed the app. The toolkit's reads of MusicXML, MuseData and EsAC through humlib,
  `GetHumdrumBuffer` and `ConvertHumdrumToHumdrum` caught nothing humlib throws.
- **The fix.** Each `exit()` throws `hum::HumlibExit` (its status and reason), and every way the toolkit goes into
  humlib catches it: the file is refused with the reason in the log, as a tool's `stoi` error is. A source scan keeps
  `exit(` out of humlib.
- **What it changes.** Such files are refused, and the process lives.

### 227. Music with no measures ends with an invisible barline (tb.78)

MuseNote plan V3_3_0_01 (root cause RC328, finding W251). Ours.

- **The cause.** `Tool_mei2hum` closed music with no measures with a plain barline, which the reader draws at its end.
- **The fix.** An invisible barline.
- **What it changes.** The Humdrum export of unmeasured music.

### 226. Each mensural layer's spine opens with its mensuration (tb.78)

MuseNote plan V3_3_0_01 (root cause RC327, finding W251). Ours.

- **The cause.** `Tool_mei2hum` wrote a staff's opening mensuration before its layers split: the reader took it into
  the first layer only, and timed the others with every level perfect.
- **The fix.** Each layer's spine opens with the mensuration.
- **What it changes.** The Humdrum export of mensural staves of several layers.

### 225. A **mens token keeps the duration it was given (tb.78)

MuseNote plan V3_3_0_01 (root cause RC326, finding W251). Ours.

- **The cause.** `Tool_mei2hum`'s grid timed a `**mens` token by its `**kern` rhythm (none), so its voice was not
  held: a staff's layers were merged and split at every line, and the file did not keep time (humlib: "Inconsistent
  rhythm analysis"; the engine, which times mensural music by its notes alone, still read the notes back).
- **The fix.** A token with no `**recip` keeps the duration it was given.
- **What it changes.** The Humdrum export of mensural music.

### 220. Every whole number humlib and the Humdrum reader read is read checked (tb.78)

MuseNote plan V3_3_0_01 (root cause RC291, finding W253). Ours: upstream's develop adds unchecked reads of its own
(see `UPSTREAM_TRACKING.md`).

- **The cause.** humlib and the Humdrum reader read whole numbers with no check: 33 `atoi`, 21 `sscanf("%d")` and 21
  `strtol` cast to `int` in humlib, 10 `sscanf("%d")` in the reader. Past an `int` they wrap or are undefined:
  `*M99999999999/4` was a meter of `1215752191/4` (`sscanf("*M%d/%d")`), and a filter's `transpose -o 99999999999`
  crashed the engine. A file's `!!!filter:` lines run humlib's tools on import, so nearly all of humlib is reachable
  from a file a user opens. (`stoi` throws, and the import and the export refuse such a file with an error: unchanged.)
- **The fix.** One checked reader (`Convert::readInt`, `Convert::scanInts`), every site moved to it with its base (10,
  16 or 36). Each site's "none" is its own no-number case: `*M99999999999/4` is no meter, as `*Mx/4` is not; a
  barline number past an `int` is no number. A source scan of humlib and the reader keeps `atoi(`, `sscanf(` with `%d`
  and `strtol(` to the checked reader.
- **What it changes.** Only numbers past an `int`.

### 219. A mensural rest's quality is written and read (tb.78)

MuseNote plan V3_3_0_01 (root cause RC289, finding W251). Ours; the reader's part a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** A rest's `@dur.quality` was neither written by the converter nor read by the reader
  (`addMensuralQuality` was called for notes only, though `DurationInterface` gives any element's quality its value).
- **The fix.** The converter writes a rest's quality (`p`, `i`), and the reader's `addMensuralQuality` takes rests too.
- **What it changes.** The Humdrum export of mensural rests with a quality, and the MEI of `**mens` rests marked `p`
  or `i`.

### 218. A mensuration's sign and levels are written and read as the reader spells them (tb.78)

MuseNote plan V3_3_0_01 (root cause RC288, finding W251). Ours; the reader's part a departure from upstream (whose
develop reads a sign-less `*met(3/2)`'s numbers since 65e0ce582, and no levels): see `UPSTREAM_TRACKING.md`.

- **The cause.** The converter wrote a mensuration with no sign and a level not set as 0 (`*met()_0332`). The reader
  took a sign's levels for its numbers, and returned at "Problem parsing mensuration" before the levels of a
  mensuration with no sign.
- **The fix.** The converter writes the sign as the reader spells it (`C`, `C|`, `O.`, `C|3/2`...), then the levels, 3
  for a level the file does not set (the engine times it so), and times such a level as 3 (it took it for 2). The
  reader reads the levels of a sign-less `*met()` (an invisible mensuration) instead of returning, and takes no level
  for a number of the sign (`*met(O)_3332` was an O numbered 3332).
- **What it changes.** The Humdrum export of mensurations, and the MEI of a sign-less `*met()` with levels.

### 217. A mensuration inside a layer is written at its time (tb.78)

MuseNote plan V3_3_0_01 (root cause RC287, finding W251). Ours.

- **The cause.** A `<mensur>` inside a layer had no case in the converter ("Don't know how to process").
- **The fix.** It is written at its time in its staff's spine.
- **What it changes.** The Humdrum export of mensural music that changes mensuration.

### 216. A mensural staff's missing layer is filled, and a **mens invisible rest is a space (tb.78)

MuseNote plan V3_3_0_01 (root cause RC276, finding W251). Ours; the reader's part a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** The converter left a mensural staff's short or missing layer unfilled, so its spine did not keep time
  ("INCOMPLETE LAYERS IN STAFF"). And the reader drew a `**mens` rest marked invisible (`yy`): `convertMensuralToken`
  sent it to `convertRest`, which has no `yy` case (`Mryy` gave `<rest dur="minima"/>`).
- **The fix.** The converter fills such a layer with invisible minim and shorter rests (`Mryy`, `mryy`, `Uryy`,
  `uryy`), whose value holds whatever the mensuration; the reader makes a `<space>` of a `**mens` rest marked `yy`, as
  the `**kern` path does.
- **What it changes.** The Humdrum export of mensural staves with a short layer, and the MEI of `**mens` `yy` rests.

### 215. A tremolo sharing a beam with other notes is a tremolo (tb.78)

MuseNote plan V3_3_0_01 (root cause RC319, finding W122). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** `checkForTremolo` found a tremolo only in a whole beamed group: a tremolo sharing a beam with other
  notes (its strokes in a `*tremolo` region) came back as its strokes (Le mille bolle blu, bars 20 and 21).
- **The fix.** Inside `*tremolo`, a run of one pitch within a beam group whose notes sum to a note value becomes that
  note's `bTrem`; the beam keeps the others. A whole-group tremolo is read as before.
- **What it changes.** The MEI of such runs.

### 209. A line break in a direction's words is written (tb.78)

MuseNote plan V3_3_0_01 (root cause RC318, finding W122). Ours.

- **The cause.** `Tool_mei2hum` did not write an `<lb/>` in a direction's words, and the words after one inside a
  `<rend>` were lost unsaid (9 songs of MuseNote's corpus, 14 directions).
- **The fix.** `\n` in `!LO:TX:t=`.
- **What it changes.** The Humdrum export of such directions.

### 208. Fingerings are written in a **fing spine (tb.78)

MuseNote plan V3_3_0_01 (root cause RC317, finding W122). Ours.

- **The cause.** The converter had no `**fing` spine: a fingering was not written (1 song, 40 fingerings).
- **The fix.** A `**fing` spine after its staff's spines.
- **What it changes.** The Humdrum export of fingerings.

### 207. Glissandos, breaths, octave lines, ornaments, pedals and rest fermatas are written (tb.78)

MuseNote plan V3_3_0_01, amended in amendments 3 and 4 (root cause RC316, finding W122). Ours.

- **The cause.** `Tool_mei2hum` had no case for a glissando (11 songs, 30), a breath mark (8, 18), an octave line (7,
  11), a mordent (4, 9), a turn (3, 6), a pedal (1, 42), or a fermata on a whole-bar rest (5, 5) or on a multi-measure
  rest ("Don't know how to process"). Help!'s glissando, which the MusicXML reader starts on a verse, had its end
  written alone, and a reader joined that end to another glissando's start.
- **The fix.** A glissando `H`/`h` (`HH` wavy), only from a note to another; a breath `,`; an octave line `*8va`...
  around its notes, which are written at sounding pitch; a mordent `M`/`W` and a turn `sS`/`s$` (delayed `SS`/`$S`), as
  the engine's reader maps them; a damper pedal `*ped`/`*Xped` on the line of its own time (RC228's placement: a
  release inside a note gets a line of its own); a fermata `;` on a whole-bar rest, and a multi-measure rest's on the
  rest of the first bar it is written out as. A mark of another pedal (`@func` sostenuto, soft or silent) is said, not
  written: `*ped` is the damper pedal's, and the reader makes no other (amendment 4: it was written as the damper's,
  so a sostenuto drawn "Sost." came back "Ped.").
- **What it changes.** The Humdrum export of these marks.

### 206. A verse's label is written (tb.78)

MuseNote plan V3_3_0_01 (root cause RC315, finding W122). Ours.

- **The cause.** `Tool_mei2hum` did not write a verse's `<label>` (121 songs, 393 labels).
- **The fix.** `*v:<label>` (and `*vv:`) in the verse's `**text` spine before its syllable.
- **What it changes.** The Humdrum export of verse labels.

### 205. The syllables of a chord, a chord's note and a grace note are written (tb.78)

MuseNote plan V3_3_0_01 (root cause RC314, finding W122). Ours.

- **The cause.** `Tool_mei2hum` wrote no syllable of a chord (a chord's own `<verse>` had no case, a chord's note no
  line of its own), nor of a grace note at a measure's start (its line was not given back): 40 songs (416 syllables),
  3 (13).
- **The fix.** `parseChord` reads `verse` and `syl` into the chord's slice; a chord note's or a grace note's verse goes
  to its own slice.
- **What it changes.** The Humdrum export of such syllables.

### 204. A beam across a barline is written (tb.78)

MuseNote plan V3_3_0_01 (root cause RC313, finding W122). Ours.

- **The cause.** `Tool_mei2hum` had no case for a `<beamSpan>`: a beam across a barline was not written (15 songs, 162
  spans).
- **The fix.** `L` and `J` (one per beam level) on its start and end notes. A span with no end, which draws nothing, is
  passed over with no warning (13,443 such spans come from MusicXML beams that are never ended: the song files').
- **What it changes.** The Humdrum export of beams across barlines.

### 203. A rehearsal mark is written before its bar's barline (tb.78)

MuseNote plan V3_3_0_01 (root cause RC309, finding W270). Ours; the reader's part a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** `Tool_mei2hum::parseReh` was "ignored for now": a rehearsal mark was not written (116 songs, 330).
- **The fix.** `!!LO:REH:t=` before the bar's barline (boxed, as in the score), the first bar's too. The reader reads
  the mark's place (`a`, `b`) and weight (`B`), as a text direction's (it drew every mark above, in plain type).
- **What it changes.** The Humdrum export of rehearsal marks, and the MEI of a rehearsal mark with a place or weight.

### 202. A tempo mark's words and metronome are written with its speed (tb.78)

MuseNote plan V3_3_0_01 (root cause RC308, finding W269). Ours; the reader's part a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** `Tool_mei2hum` wrote a `<tempo>` as `*MM` only, which sets the speed and draws nothing: no tempo with
  text came back, its words ("Moderately bright", 178 in 161 songs) and its metronome mark (`♩ = 100`, the note a SMuFL
  glyph, 184 in 175) lost.
- **The fix.** The text is written with its `*MM` as `!LO:TX:a:tempo:t=` on its staff, on the line of its own time
  (RC228's placement); a SMuFL metronome note as Humdrum's name for it (`[quarter]`, `[quarter-dot]`...), a glyph with
  no name passed over with a warning; the words' style, italic or bold, as the line's (`i`, `B`), from the first rend
  that holds words (a line holds one style; a tempo's words are drawn bold where nothing says otherwise, so normal
  weight cannot be said). The reader draws a note at the size its brackets name (`[quarter|100%]`), as it does in any
  other text (it drew 70% whatever the file said), and sets a text with a metronome mark in the style its line names,
  as any other text (`addTempoDirection()` took the style and used none: italic or bold words before a metronome mark
  came back plain).
- **What it changes.** The Humdrum export of tempo marks with text, and the size of a bracketed note and the style of
  a text with a metronome mark in a Humdrum text.

### 201. Each bar's number is written on its barline (tb.78)

MuseNote plan V3_3_0_01 (root cause RC307, finding W268). Ours.

- **The cause.** `Tool_mei2hum` never numbered a measure (`GridMeasure::setMeasureNumber` was never called): every
  barline was written `=`, the read-back had no `@n`, and no bar number was drawn. A bar with a blank number
  (`<mNum/>`, 225 songs) likewise.
- **The fix.** A measure's whole-number `@n` numbers its barline when the bar has no blank `<mNum/>`; the first bar
  gets `=N-`.
- **What it changes.** The Humdrum export of every score.

### 200. A group of one staff that the decoration names keeps its symbol (tb.78)

MuseNote plan V3_3_0_01 (root cause RC312, finding W122). Ours, and a departure from upstream: see
`UPSTREAM_TRACKING.md`.

- **The cause.** `processStaffDecoration` dropped the symbol of a group of one staff that the decoration names
  (`{s1}`, `[s1]`): a one-staff piano lost its brace (837 songs of MuseNote's corpus, 589 live).
- **The fix.** Such a group keeps its symbol; `[*]` over one staff and groups of several staves are read as before.
- **What it changes.** The MEI of such decorations.

### 199. Staff groups keep their symbol, bar-through and name (tb.78)

MuseNote plan V3_3_0_01 (root causes RC311 and RC178, finding W122). Ours.

- **The cause.** `Tool_mei2hum` wrote a score's staff groups with no symbol, bar-through or name: it read MEI 3's
  `@barthru` and `@symbol` only (not MEI 4's `<grpSym>` and `@bar.thru`), took an absent bar-through for through,
  missed a staff that follows a group in its count (`s1{` got no comma: 9 Crimes counted 1 and wrote nothing), and
  wrote no group name. Read back, no decoration gave the reader's default: a brace over two staves, a bracket over
  three (955 songs, 957 groups; 117 group names). And every unnamed staff took the scoreDef's first label (RC178).
- **The fix.** The decoration from `<grpSym>` or `@symbol` and `@bar.thru` (or `@barthru`), absent = not through, for
  every score of two or more staves and a one-staff group with a symbol; each group's name as `*groupN` with `*I""`
  and `*I''`. A staff's name and abbreviation come from its own `<label>` and `<labelAbbr>` only. A staff with an
  instrument and no name comes back named by its instrument's code, and a piano (program 0) on one is written with no
  code: the format's, as the engine reads it (RC343, accepted: an empty name, `*I"`, is an indent there).
- **What it changes.** The Humdrum export of every score of two or more staves, and of named staves.

**Gate of tb.78** (patches 199 to 209, 215 to 220 and 225 to 254, MuseNote plan V3_3_0_01 and its amendments 1 to 4, on
tb.77; built and gated on tb.77 first, 2026-12-03 to 08, then with tb.79 in one run, 2026-12-08). First, on tb.77,
before patch 207's amendment (a pedal other than the damper said, not written). Native: the suite, 807 cases (265,095
assertions), and under ASan, integer-divide-by-zero, signed-integer-overflow and float-cast-overflow 806 (265,078), no
report; `leaks --atExit` on the tb.78 cases: none. `test_tb78_humdrum_round_trip_engine.cpp`'s 67 cases, each run alone
on tb.77: 66 fail for their own causes (59 by their checks, 6 by a crash, SIGSEGV, 1 by the process's end in humlib's
`exit()`); the 67th, RC354's, shows tb.77's fault only under a tool (10 leaks, 2,000 bytes, under `leaks --atExit`; none
on tb.78). Every song of the catalog (3,659) loaded and played, and every corpus song's Humdrum export (3,768) read
back, under `leaks --atExit`: none leaks. Parity against tb.77: 26,951 outputs, 9 differ, each the MEI of a Humdrum
input (Calypso, Can You Feel The Love Tonight, Cavatina, Daniel, Don't Speak, Hold Me, I'm Forever Blowing Bubbles,
Nikita, Smoke Gets in Your Eyes), by the measures patch 242 now keeps; no SVG, MIDI, timemap or pitch map; seeded ids
3,788 of 3,788 the same on a fresh thread; every input reads back from its MEI (4,182). The locator: no failure but in
six of those Humdrum files, 354 notes, each the same note (its id and fingerprint kept), only its measure's ordinal
moved by the measures 242 keeps before it. Every corpus input under ASan and UBSan: 13 reports in 12 processes, tb.77's
13; exit codes the same (15,948 inputs). MuseSync's 24 starters: the same. The frozen readers: 194 ABC and 3,768
MusicXML files, the same. Render history (3,198 songs, 21,186 pages at the reader's four widths): nothing moved. The
beams' own stems (15 songs, preview and reader): as on tb.77. The reader's switch: 0 of 12,792 song-widths drawn
otherwise, paged or continuous, and none after a switch. The lyric gate: 2,676 songs, none judged otherwise. The taps:
2,556 song-layouts, none worse, none mended. MuseNote's export gate (the same export code on tb.77 and tb.78; 3,768
corpus and 2,541 live songs exported, none failed): MusicXML and ABC as on tb.77; the Humdrum read-back's marks, 158,596
(corpus) and 107,803 (live), none moved; the songs whose read-back differs in a kind's count, 1,480 on tb.77 to 1,193
(corpus) and 538 to 384 (live), each kind judged by its verdict (`tool/export_gate/known_humdrum_kinds.tsv`); read back
with other bars, 236 to 214 and 181 to 165; the kinds seen, 328, are `test/fixtures/mei_kinds_seen.txt`. Then 207
amended: the suite 808 (265,107), the tb.78 cases under ASan and UBSan 67 (2,309), no report, and under `leaks --atExit`
none; its case fails on tb.77. Then with tb.79's patches (221 to 224, 255 to 257), tb.77 against tb.78 and tb.79 in one
run: the suite 830 (265,410), and under ASan and UBSan 829 (265,393), no report; every other number above the same, but
one SVG (Love (yiruma): tb.79's pedal lines, each one polyline) and one line of a sanitizer report
(`view_control.cpp:2177` is `:2222`, the same statement, moved by patch 257's lines above it).

### 214. The ABC reader ends a held syllable's line where its "_"s end (tb.77)

MuseNote plan V3_2_0_119 (root cause RC295). Ours.

- **The cause.** In the words (`w:`) of `abc::Reader`, a `_` held the syllable before it for one more note and a `*`
  passed a note over, but nothing marked where a hold ended. The walk (`PrepareLyricsFunctor`) held the syllable on
  over every note after it, the notes a `*` passed among them, to its verse's next syllable or the layer's last note:
  `la _ * *` drew its line under 3 notes, not 1. A line of words carried on by `+:` dropped the hold (`w: la` and
  `+: _ so`: the `_` held nothing).
- **The fix.** The note after a held syllable's last `_` is given an empty syllable, MEI's end of a line, unless words
  come to it (`EndHold`), when the hold is over: at a `*` or another blank syllable, a `|`, a new verse, the next line
  of music, or the tune's end. A held syllable inside a word gets none: its hyphen goes on to the word's next
  syllable. A `*` still passes its note over
  with no syllable of its own; it ends a hold pending before it, and a `_` after it holds nothing. The voice keeps the
  note of its last syllable (`m_lyricLast`), so a line of words carried on by `+:` carries the hold on. The writer
  builds these empty syllables after the file's tunes (`BuildEnds`), each verse among its note's verses by its number:
  an object takes the next id the seed gives, and built at their notes they gave every element after them another id
  than the loads before (users' saved results key on them).
- **What it changes.** The MEI, and so the lines drawn, of ABC words with `_` (none of the 194 ABC files of
  MuseNote's corpus has one): an empty syllable on the note after a hold. No other element's id moves (the ids of the
  pages and systems made after the load do, which every layout makes again). Limit: a hold that reaches the last note
  of its line of music gets no end (the note after it is on the next line), and runs on as before.

### 213. A system's lyric rows are its verses' that draw there (tb.77)

MuseNote plan V3_2_0_119 (root causes RC294 and RC300, findings W257 and W262). Ours. Its second part does for every
syllable what upstream's a09acec (develop, 2026-07) does for the first.

- **The cause.**
  - (a) `AlignVerticallyFunctor::VisitVerse` gave every verse a row in its system, a verse of empty syllables only
    too. An empty syllable draws nothing: the one that ends a held one (a MusicXML 3.0 `<extend type="stop"/>`,
    upstream 7d781df87), or an empty MusicXML lyric (`<text></text>`). Under a system with no other syllable of its
    verse, its row was left blank (W257: 35 of MuseNote's songs at some width).
  - (b) A syllable's line or hyphen drawn on into a later system took no row there when its verse sang nothing in that
    system. `VisitStaff` added the row only where the verse's place among the rows was the first, which it is only once
    it has its row: it never added one. With verses not collapsed (the apps' setting), a system keeps rows for its
    verses up to the highest it sings. A higher verse's piece was drawn in space the system never kept: over the next
    system's chord symbols, below the page's end, or on another verse's piece (W262).
  - (a)'s blank rows were what made room for other verses' lines in 8 of MuseNote's songs (Dominique's verses 3 to 6
    lose their last lines below the page without them), so (a) needs (b).
- **The fix.**
  - (a) A verse with no word (every syllable empty) and no label takes no row. A verse with no word is given no
    abbreviated label to draw (`AdjustSylSpacingFunctor`).
  - (b) Every syllable among the staff's spanning elements (`m_timeSpanningElements`: a line or hyphen drawn into the
    system from a syllable of one before) adds its verse's row. A verse added twice is one row.
- **What it changes.** The lyric rows, and so the heights of the systems below them. At the reader's four widths, (b)
  adds a row in 714 song-widths (439 of MuseNote's songs), (a) drops a blank row in 73 (27 songs), and both move rows
  in 19 more (9 songs). Page counts move in 13 song-widths.

### 212. A verse's last line ends where its tie or slur ends the melisma (tb.77)

MuseNote plan V3_2_0_119 (root cause RC293, finding W255). Ours.

- **The cause.** A held syllable (`@con="u"`) whose verse sings no later syllable in its layer had no end but the
  layer's: `PrepareLyricsFunctor::VisitDocEnd` ended its line at the layer's last note. That is upstream's rule, meant
  for an excerpt. MusicXML 2.0's bare `<extend/>` (every one of MuseNote's 18,168) leaves a melisma's end to the music,
  and the reader's `@con="u"` reads it as MEI's (the verse's next syllable). A verse's last word's line ran to the
  song's end: 698 lines in 562 songs, 61 under more than 100 notes (Under The Bridge, verse 2's "cry": 293 notes, 12
  systems).
- **The fix.** At the walk's end, a verse's last syllable, when it is a line, ends where the notation ends its
  melisma, if that is sooner than where it ends now. The notation's end is the later of two: where its tie chain ends
  (each tie on to the next) and where its slur ends, from its note or chord (a chord's note is its chord). The walk
  records each tie and slur by the note or chord it starts on (`VisitTie`, `VisitSlur`), and each note and chord's
  place (`m_order`). A phrase mark is no slur here (`VisitPhrase`): it spans a phrase, not one syllable's notes. A line
  is never lengthened, and a line its file ended (with an empty syllable) is left as it is. The ends patch 211 gives
  are kept until the walk ends (`m_lineEnds`), and each line's end is set then, once: `SetEnd` asserts that an end is
  set once, and a line a rest ended may end sooner, where its tie or slur ends.
- **What it changes.** After patch 211, 85 more verse-end lines (71 songs) end at their tie or slur. Of the 698, 70
  still run over more than 3 notes (63 songs), the longest 56 (Brabant): their files' (MuseNote's group 8). MuseScore
  4.6 ends none of these lines at a tie or slur; it keeps patch 211's end.

### 211. A rest ends a held syllable's line (tb.77)

MuseNote plan V3_2_0_119 (root cause RC293, findings W256 and W255). Ours.

- **The cause.** A held syllable (`@con="u"`) was held over every note up to its verse's next syllable, rests and all:
  nothing in `PrepareLyricsFunctor`'s walk ended a line at a rest. MusicXML 2.0's bare `<extend/>` leaves the end to
  the music, and the reader's `@con="u"` reads it as MEI's. A line past a rest was drawn on to the note before its
  verse's next syllable, bars on (Torn, verse 2's "touch,": bar 29 to bar 80), or, with none to come, to the layer's
  last note.
- **The fix.** A rest, a bar's rest, bars of rest or a gap of the layer (`VisitRest`, `VisitMRest`,
  `VisitMultiRest`, `VisitSpace`, `VisitMSpace`) ends the line of each held syllable still open in the walk, on the
  note before it (`EndLines`). A syllable on that note itself gets no end, and draws no line: an end on its own note
  drew a stub under a syllable narrower than its note (upstream's `VisitDocEnd` gives no end equal to its start
  either). A word's hyphen (a first or middle syllable) goes on to its next syllable.
- **What it changes.** 231 lines in 130 of MuseNote's songs end before their rest (a rest 224, a bar's rest 2, a gap
  5); 26 of them draw no line, the rest coming right after the syllable's own note. Of the 698 verse-end lines, 194
  (155 songs) end at their next rest. MuseScore 4.6, reading 342 of these songs itself, ends 401 of the 402 lines this
  moves where it does (the other crosses a gap, which MuseScore does not keep).

### 210. A hyphen with no syllable to go to draws nothing (tb.77)

MuseNote plan V3_2_0_119 (root cause RC242's engine part, finding W215). Ours: upstream's develop draws it to the
layer's last note.

- **The cause.** A word's first or middle syllable whose verse sings no later syllable in its layer had its hyphen
  ended at the layer's last note (`PrepareLyricsFunctor::VisitDocEnd`, upstream's rule, meant for an excerpt): 203
  hyphens in 175 of MuseNote's songs were drawn on past their verse's end, 13 under more than 100 notes (When You're
  Gone, verse 2: 263 notes). 123 of the 203 end a sentence or clause: the word had ended, and its mark is the file's
  error (MuseNote's song files, group 8).
- **The fix.** Such a hyphen has no end, and draws nothing. Only an excerpt (`openControlEvents`) runs it on to the
  end as upstream's does: to the last note, or from the last note to the last measure's right barline.
- **What it changes.** The 203 hyphens. The syllables keep their marks in the MEI (`@wordpos`, `@con`).

**Gate of tb.77** (patches 210 to 214, MuseNote plan V3_2_0_119 and the choices of its steps 2 and 3, on tb.76; built
and gated on tb.75 first, then with tb.76 in one run, 2026-12-03). First, on tb.75. Native: the suite, 709 cases
(261,554 assertions), and under ASan, integer-divide-by-zero, signed-integer-overflow and float-cast-overflow 708
(261,537), no report; `leaks --atExit` on the tb.77 cases: none. `test_tb77_lyric_connectors_engine.cpp`'s 23 cases on
tb.75: 17 fail for their own causes, 6 keep what it does (an excerpt's hyphen, a word's hyphen over a rest, a line to
its verse's next syllable, a line inside its verse, a line its file ends, a phrase mark). The ASan build, its asserts
on, stopped a first run: 212 set again the end of a line 211 had ended at a rest (`TimeSpanningInterface::SetEnd`
asserts an end is set once; a release build overwrote it). The ends are now kept until the walk ends and set then, once;
nothing drawn changed. Each of 42 breaks (each part of each patch undone in turn) fails its case: 210, 2 (the hyphen
drawn again; an excerpt's dropped too); 211, 7 (each kind of rest and gap ending no line, a rest ending a hyphen, a line
held on its own note ended there); 212, 15 (no tie, no slur, a tie chain's first tie, the slur over a longer chain, a
slur lengthening, a line its file ended or one inside its verse ended again after a rest, a word's last syllable, a line
a rest ended left past its tie, the line drawn on again, a chord's tie, a chord with no place in the walk, a phrase mark
as a slur, a rest's end set at once, the ends never set); 213a, 2; 213b, 2 (no row; only the first syllable's, upstream
a09acec80's); 214, 14 (among them three for the ids: an end built at its note, after its note's later verses, after each
tune). A logging copy of the five ends each of the 350,757 syllables of MuseNote's 2,294 current songs with words where
the plan's measure did, none otherwise. Parity against tb.75: 26,951 outputs, 690 SVGs differ, each only in a
connector's pieces (504), in connector pieces and lyric rows (157), in lyric rows (26, heights only) or in the layout's
own ids (3); no MEI, MIDI, timemap or pitch map. No element of the document takes another id; the objects a layout makes
(systems, a line's starting clef, key and meter, a connector piece's box in a later system) take others where fewer
connectors are drawn, each connector drawn taking one (`View::DrawSylConnector`'s temporary `Syl`). Seeded ids 3,788 of
3,788 the same on a fresh thread; every input reads back from its MEI (4,182). Render history (3,198 songs at the
reader's four widths): 21,186 pages (tb.75: 21,175, the rows given), no box moved. MuseSync's 24 starters: the same as
on tb.75. The reader's switch: 526 of 12,792 song-widths place their staves otherwise paged (297 songs), 539 continuous
(300 songs), where rows are given or taken; none drawn otherwise after a switch. The lyric gate: 2,676 songs, none
judged otherwise. The taps: 2,556 song-layouts, none worse, none mended. (Each against V3_2_0_114's gate runs, made on
tb.75's own source.) Then with tb.76, in one run (MuseNote's V3_2_0_116 gates, on tb.76 with the five): the suite, 741
cases (262,792 assertions), and under ASan with UBSan 740 (262,775), no report; `leaks --atExit` on tb.76's and tb.77's
55 cases and on every song (3,659): none. Every output of the parity set (26,951), the render history, the reader's
switch, the lyric gate, the taps and the starters is the five's on tb.75 (tb.76 alone changes none); the locator: no
failure; the corpus under ASan and UBSan: 13 reports, tb.75's own (W265); the frozen readers: the same; MuseNote's
export gate on its corpus and its live catalog: no song-aspect worse. A logging copy of tb.76 with the five ends each
syllable of the 2,656 current songs as the five did on tb.75.

### 198. Each toolkit keeps its own Humdrum buffer (tb.76)

MuseNote plan V3_2_0_116's amendment 3 (root cause RC302, finding W264). Ours: upstream's develop has the same code
(static since 78ef177c7, 2017).

- **The cause.** `Toolkit::m_humdrumBuffer` was a static member, one for every toolkit, and each constructor set it to
  NULL without freeing it. A Humdrum text one toolkit had converted (`ConvertMEIToHumdrum`) or loaded leaked when
  another toolkit was made while it was held; MuseNote does that on a Humdrum export followed by an import or a library
  preview, each on a fresh toolkit. And one toolkit's `GetHumdrum` gave what another had loaded or converted last.
- **The fix.** The buffer is each toolkit's own member, as `m_cString` beside it is: the constructor, `SetHumdrumBuffer`,
  `ClearHumdrumBuffer` and the destructor act on the toolkit's own. Only `toolkit.h` and `toolkit.cpp` use it (the C
  wrapper calls `GetHumdrum`).
- **What it changes.** A toolkit's Humdrum stays its own, and none leaks: tb.76's cases under `leaks` leak nothing
  (tb.75's code: 4 buffers). No output changes.

### 197. A decoration's bare spine number the score does not have is left out (tb.76)

MuseNote plan V3_2_0_116's amendment 2 (root cause RC298, finding W260). Ours: upstream's develop has the same code.

- **The cause.** `HumdrumInput::processStaffDecoration` took a spine number written bare in a system decoration (no
  `s`) as a spine index, unchecked. Counted by `found.at`, a number past the score's spines threw `std::out_of_range`,
  and the import refused the whole file (`{(s1)2(s2)}` over two staves). With a `*` in the decoration that count is
  skipped, and the number indexed `m_staffdef` past its end (`[*]2`: ASan's heap-buffer-overflow on tb.75).
- **The fix.** A bare number that names no spine of the score is -1, which the loop already skips ("spine does not
  exist in score"), as the removal step drops a staff the score does not have. A spine named twice stays invalid.
- **What it changes.** Files with such a decoration load. MuseNote's export writes `s` numbers only, and none of the
  parity set's Humdrum inputs has a decoration: no output changes.

### 196. A bar's marks are stamped in the meter it writes (tb.76)

MuseNote plan V3_2_0_116's amendment 1 (root cause RC284, finding W248). Ours: upstream's develop has the same code.

- **The cause.** The reader stamps a staff's `@tstamp`, `@tstamp2`, hanging ties and a barline's fermata or breath in
  its own meter (`ss.meter_top`, `ss.meter_bottom`), which was not always the meter it writes. Mid-score,
  `setTimeSig` read a breve meter's unit again after the breve rule in two branches (`*M3/0` under `*met()` or
  `*met(Z)` written `3/0`, not valid MEI, every mark stamped at 1) and doubled its count again in a third (`12/1` under
  `*met(O)` or `*met(C|)`). A `%`-meter, which writes no meter but one, was stamped in unit -1 mid-score (a mark at
  0.333 for 3.667) and in the number before its `%` at the start.
- **The fix.** The count and unit are read once, with the breve rule (unit 0: twice the count over 1), and every branch
  writes them (the `*met(3)` and `*met(2)` branches draw their sign's number, as before); the marks are stamped in the
  meter written. Where a `%`-meter writes none, the stamping meter stays the one the engine keeps; the one it writes
  (`*met(3)` over `3%2`, written `3/1`; `isTripletWholeMeter`, shared by both writers and the stamping) is stamped in
  it. A barline's fermata or breath in a `%`-meter's bar stays where the engine's meter ends the bar: the engine has no
  meter for such a bar.
- **What it changes.** The meter and the marks' stamps of a mid-score breve meter and of `%`-meters; none is in the
  parity set (no output changes).

### 195. A `%` with no digit before it gives no rhythm (tb.76)

MuseNote plan V3_2_0_116's amendment 1 (root cause RC286, finding W250). Ours: upstream's develop has the same code.

- **The cause.** humlib's two `**recip` readers (`Convert::recipToDuration`, `recipToDurationIgnoreGrace`) read a `%`
  token's number from its first digit: with none (`%c`) from the byte before the token (ASan on tb.75:
  stack-buffer-underflow), and with digits only after the `%` (`%2c`) those twice, as 2/2.
- **The fix.** The number of a reciprocal rhythm stands before its `%`; a token with none gives no rhythm (0), as one
  with no digit at all already does. Applies after 189.
- **What it changes.** Only such tokens, which no parity input has.

### 194. A mark is stamped in the meter of its own staff (tb.76)

MuseNote plan V3_2_0_116 (root cause RC278, finding W237). Ours, and a departure from upstream, which stamps in one
staff's meter (its issue #3515, open): see `UPSTREAM_TRACKING.md`.

- **The cause.** `HumdrumInput::getMeasureTstamp` stamped every mark in the lowest staff's meter (`ss.back()`,
  upstream's "temporary fix" for #3515, to match the engine's one unit), while a hairpin's end
  (`getMeasureTstampPlusDur`) and the other stamps used the spine's staff: on staves of different units a chord
  symbol came at another beat, and a hairpin's two ends were in two units. A dynamic, hairpin or text a `**dynam` spine
  places on another staff, a trill's end on a cross-staff note and a rehearsal mark's offset took another staff's
  meter too.
- **The fix.** Every stamp is made in the meter of the staff the mark is written on (`getStampStaff`,
  `getWrittenStaffIndex`: its first `@staff`, the top staff for none, where the engine draws and times it), set before
  the stamp (`handlePedalMark` sets its pedal's staff first). A mark on no staff (`@staff="0"`, a figured bass left of
  every `**kern`) keeps the lowest staff's: the engine times it in the measure's unit.
- **What it changes.** The stamps of marks on staves whose meter unit differs from the lowest staff's. Lands with 193:
  either alone mistimes such a mark. No parity input has staves of different units (step 0): no output changes.

### 193. A mark's beat is a beat of its own staff's meter (tb.76)

MuseNote plan V3_2_0_116 (root cause RC277, finding W237). Ours, and a departure from upstream's one unit a measure
(its own comment: "Obviously this will not work with different time signature").

- **The cause.** MEI's `@tstamp` is a beat of the written meter of the mark's staff. `PrepareTimestampsFunctor::
  VisitMeasureEnd` filed every `@tstamp` and `@tstamp2` of a measure by its beat alone
  (`TimestampAligner::GetTimestampAtTime`), and `AlignHorizontallyFunctor::VisitMeasureEnd` timed every one in one unit,
  the last layer's. On staves of different units (6/8 over 3/4) a mark of the other staff was drawn, played and mapped
  at the wrong time, whatever format the score came from.
- **The fix.** Filing: one timestamp per beat and meter unit, the unit of the mark's staff (its first `@staff`; the top
  staff for one with none or with `@part="%all"`, where `GetTstampStaves` draws it). The functor follows each staff's
  unit as `ScoreDefSetCurrentFunctor` does: the score's scoreDef, a scoreDef's meter for every staff, a staffDef's for
  its own, a layer's `meterSig` to that layer's end. Timing: each timestamp after the first beat in the unit its
  staff's layers ended with in the measure (recorded at each layer's end); up to the first beat, a place the same on
  every staff, in the measure's unit, as `MeasureAligner::SetInitialTstamp` places it. A staff with no layer in the
  measure has no unit there: its mark is filed and timed in the measure's.
- **What it changes.** Marks of staves whose unit differs from another's: drawn and played at their own staff's beat.
  Where staves share a unit (3/4 over 4/4 included) one timestamp per beat is made in the same order, so every
  generated id is the one tb.75 gave. Parity against tb.75: 26,951 outputs, none differ.

### 192. A decoration's numbers are read whole (tb.76)

MuseNote plan V3_2_0_116's amendment 1 (root cause RC285, finding W249). Ours: upstream's develop has the same code.

- **The cause.** The reader added up a system decoration's digits in an int, in the step that removes a staff the
  score does not have (`getStaffNumbers`) and in the reading of each number (`processStaffDecoration`): undefined past
  `INT_MAX` (UBSan), and on tb.75 `s4294967298` wrapped to `s2`, so `{(s1,s4294967298)}` braced staves 1 and 2.
- **The fix.** One reader (`decorationNumber`) gives a number, or -1 when it has more digits than an int holds;
  `getStaffNumbers` gives the numbers as written, so the removal step takes out an over-long staff number as one the
  score does not have (the decoration is invalid: the default bracket). Every number that fits reads as before.
- **What it changes.** Only decorations with such numbers, which no parity input has.

### 191. A chord tone's grace is its chord's (tb.76)

MuseNote plan V3_2_0_116 (root cause RC275, finding W110). Ours: upstream's develop has the same code.

- **The cause.** `Tool_mei2hum::parseNote` judged a chord tone's grace by the note: for each grace tone it queued the
  whole chord, and `parseChord`, seeing no `@grace` on the chord, still wrote the chord as a timed token. A plain chord
  whose notes say grace came out twice as grace tokens (`8qcc 8qee`) and once as a timed blank, and the read-back was
  late; one whose grace tone came before a plain one was queued again from each tone (`processGraceNotes` →
  `parseChord` → `parseNote`) until the stack ran out.
- **The fix.** A chord is a grace when its `@grace` says so, or when all its notes say the same one (`chordGrace`: 190's
  rule); such a chord is queued once, and patch 102's path (RC122) writes it. A chord only some of whose notes
  say grace, or whose notes disagree, is written plain, as the engine reads it.
- **What it changes.** The Humdrum export of chords whose notes carry the grace; no parity input has one.

### 190. A chord whose notes all say grace is a grace chord (tb.76)

MuseNote plan V3_2_0_116 (root cause RC274, finding W110). Ours: upstream's develop has the same code.

- **The cause.** The engine takes a chord's grace from the chord's own `@grace` only (`LayerElement::IsGraceNote`, a
  chord tone through its chord; the MIDI's grace kind; the slash through the stem). MEI lets the notes carry it: a
  chord written plain whose every note says grace was timed and played as a full chord (the note after it came an
  eighth late).
- **The fix.** The MEI reader, where such a chord enters (the other readers set the chord's grace themselves), gives a
  chord with no `@grace` the grace all its notes say. Notes that disagree, or a chord only some of whose notes say
  grace, leave it plain. The notes keep their own `@grace`, and `getMEI` writes the chord's.
- **What it changes.** Such chords; no parity input has one.

### 189. A HumNum's value is made in 64 bits, the nearest that fits past an int (tb.76)

MuseNote plan V3_2_0_116 (root cause RC273, finding W109's humlib part). Ours: upstream's develop has the same code.

- **The cause.** humlib's `HumNum` did its arithmetic in int before it reduced: its `+`, `-`, `*` and `/` formed
  `a1*b2`, `b1*b2` and the like, `/(int)` negated its divisor, `setValue(string)` added up digits in an int, and
  `gcdIterative` negated its result; the `**recip` readers added up a duration's digits in an int and made 2 to the
  dots an int from a double. Past `INT_MAX` undefined: a Humdrum export of a tuplet of 999,999,999 wrote a negative
  rest (`8%-203537579ryy`), and its read-back never finished laying out.
- **The fix.** One maker, `HumNum::fit`, makes every value from 64-bit terms: the reduced fraction, or, if a term does
  not fit an int, the fraction nearest to it toward zero whose terms fit (`vrv::Fraction::Fit`'s algorithm, patch 44,
  copied: humlib does not depend on vrv). The sign is on the numerator (a division by a negative left it on the
  denominator, where `isNegative()` did not see it); a zero denominator is kept as `reduce()` kept it.
  (`getDurationNoDots(HumNum scale)`, called nowhere, is left as upstream's.)
- **What it changes.** Values past an int's terms; every value whose terms fit is the one tb.75 made. Parity: no
  output changes.

### 188. A hidden rest's space is made where it is placed (tb.75)

MuseNote plan V3_2_0_114's amendment 1 (root cause RC264, finding W238). Upstream's code (its 6.2.0 reader, kept
frozen, has it too).

- **The cause.** `MusicXmlInput::ReadMusicXmlNote` made a `Space` for every hidden rest (`print-object="no"`) before it
  knew what the rest becomes, and only the branch for a rest with a `<type>` used it. A typeless rest that fills its bar
  became an `mSpace`, one that does not a gap with a `Space` of its own (MuseNote RC56): the first `Space` was neither
  placed nor freed, one for each such rest at each load (5 of MuseNote's songs, 42 objects a load). And what a typeless
  rest that fills its bar carries (a fermata, a dynamic) named the unplaced `Space`, an id no element held: it was lost.
- **The fix.** Each branch makes what it places, and the element read is the one placed: the `mSpace` too. A typeless
  rest still takes the id the unplaced `Space` took (`Object::GenerateHashID`, no object made), so the seeded ids after
  it are the ones every load gave: users' annotations key on them. (Without it, every id after a song's first typeless
  hidden rest moved: parity found 30 outputs of those 5 songs differing in their ids alone.)
- **What it changes.** Memory; and a fermata or dynamic on a typeless hidden rest that fills its bar, now on the
  `mSpace`, and drawn. No song of MuseNote's has one: parity, 0 outputs differ.

### 187. A change of transposition is read where it stands (tb.75)

MuseNote plan V3_2_0_114 (root cause RC263, finding W109's MusicXML transposition). Ours.

- **The cause.** The MusicXML reader took a part's `<transpose>` from its first `<attributes>` only (`readTranspose`).
  `ReadMusicXmlAttributes` read a later bar's key and meter (`RecordStaffChanges`, `ResolveStaffChanges`: MuseNote
  RC127) but not its `<transpose>`, so a part that changes transposition (a clarinet from B-flat to A) played the rest
  at the first one: its MIDI and its pitch map off from there.
- **The fix.** A later `<transpose>` is recorded as its staff's change, from any `<attributes>` of the bar (a numbered
  one its staff's, one with no number each staff's of the part), and written where it differs from the transposition in
  effect, in a staffDef of the bar's scoreDef, as a key of a staff's own is. The MIDI writer follows a staffDef's
  `@trans.semi` already (`GenerateMIDIFunctor::VisitStaffDef`). `ResolveStaffChanges`' finding or making of the bar's
  scoreDef and a staff's staffDef is one lambda each, for keys and meters as before and for transpositions.
- **What it changes.** The MEI, MIDI and pitch map of a part that changes transposition after its first bar (none of
  MuseNote's songs); nothing drawn.

### 186. The mensural durations carry a Fraction (tb.75)

MuseNote plan V3_2_0_114 (root cause RC262, finding W109's mensural durations). Ours: upstream's develop has the same
code.

- **The cause.** `Proport::Cumulate` multiplied nested proportions' `@num` and `@numbase` in an int, and
  `DurationInterface::GetInterfaceAlignmentMensuralDuration` multiplied the element's own (and 2 or 3 for perfecta and
  imperfecta) in: a file's large numbers overflowed (undefined behaviour; two proportions of 50,000 went negative and
  timed the notes after them backwards). A `@numbase` of 0 (no valid MEI) made a note last nothing. (A division by a 0
  `@num` was guarded already: `Fraction`'s `operator/` returns the dividend.)
- **The fix.** Each product is a `Fraction`'s (its terms fitted to an int, `Fraction::Fit`, patch 44), and the ratio the
  duration takes is one `Fraction`, the element's own ratio taken whole (exact where its terms are). A term of 0 or
  less counts as 1, as a tuplet's does (MuseNote RC210).
- **What it changes.** The times of mensural notes whose ratios pass an int, or hold a 0.

### 185. Every MIDI event's tick is made one way, the largest a tick holds past it (tb.75)

MuseNote plan V3_2_0_114 (root cause RC261, finding W109's MIDI writer). Ours: upstream's develop has the same code.

- **The cause.** `GenerateMIDIFunctor` gave each event a time in quarter notes times the ticks a quarter, a `double`
  made an `int` at each call (notes, held notes' offs, tempos, pedals, lyrics, time signatures, a beat repeat's copies):
  past 17,895,697 quarter notes (`INT_MAX` ticks at 120 a quarter) undefined behaviour (UBSan: float-cast-overflow).
  A beat repeat's empty loop counted an int up to the beat's ticks.
- **The fix.** One conversion, `MidiTick`: past `INT_MAX`, `INT_MAX`; below 0, or no number, 0 (patch 44's rule: past
  what the terms hold, the largest they hold). Every event's tick goes through it. The empty loop is removed. (The MIDI
  library's own writer clamps a delta past what a file holds, as before.)
- **What it changes.** The MIDI of times past 17.9 million quarter notes, which no real score reaches.

### 184. What the engine detaches is freed (tb.75)

MuseNote plan V3_2_0_114 (root cause RC260, finding W89). Ours: upstream's develop has the same code.

- **The cause.** `ExpansionMap::Expand` removed the parts an order of play never plays (a section, an ending, a rdg or
  lem: `DetachChild`) and dropped them, so each load that leaves a part out kept it until the app quit (30 of
  MuseNote's songs, 12,249 objects a load; the playback document is made again at each load). They cannot be freed
  where they are detached: the map's records of the document as written (`m_writtenIds` and `m_shownIds`, which
  `FindWritten` follows up the parents, and the written score definitions) point into them until every expansion has
  run. The class, from an audit of every `DetachChild` (35 call sites; 32 move or delete what they detach): two error
  paths of the MEI reader dropped it, a score whose first child holds no score definition its subtree, and a tuplet
  over a `tupletSpan` every child that was no layer element (an editorial element, with the notes it holds).
- **The fix.** The map keeps what Expand removes (`m_removed`) and frees it when it clears its written ids (and in its
  destructor). The score definition's error path frees its subtree; the tuplet takes every child of its span.
- **What it changes.** Memory; and a `tupletSpan` over an editorial element keeps the element.

**Gate of tb.75** (patches 184 to 188, MuseNote plan V3_2_0_114 and its amendment 1, on tb.74; built and gated on tb.73
first, 2026-12-01 and 02). Native: the suite, 686 cases (261,007 assertions), and under ASan, integer-divide-by-zero,
signed-integer-overflow and float-cast-overflow 685 (260,990), no report. `test_tb75_hardening_engine.cpp`'s 11 cases
on tb.74: 6 fail for their own causes (the MEI reader's error paths, the three mensural cases, the change of
transposition, the hidden rests' fermata); 2 show tb.74's fault only under a tool (the left-out parts, 4,080 leaks under
macOS's `leaks --atExit`; the tick, UBSan's float-cast-overflow); 3 guard the fix and pass there (a slur into the
ending left out, under ASan; a transposition said again, read as before; the ids a seeded load gives after typeless
hidden rests). Each of 10 breaks (each part of each patch undone in turn) fails its case or leaks: Expand's parts
dropped, 4,080 leaks; the score definition's error path, 100; the `tupletSpan`'s child, the case fails; the ticks made
ints, UBSan (4.8e+10 outside an int); the element's own ratio in an int, and a term of 0 kept, fail; `Cumulate` in an
int, UBSan's signed overflow; a later transposition recorded nowhere, fails; 188's id call undone, the ids case fails;
188 undone whole, 252 leaks and its case fails. Every song of the catalog (3,659) loaded and played under `leaks
--atExit`: none leaks, each played to its end (tb.74: 35 songs, 12,291 objects a load). Parity against tb.74: 26,951
outputs, none differ (none against tb.73 either); seeded ids 3,788 of 3,788 the same on a fresh thread; every input
reads back from its MEI (4,182). Render history (3,198 songs, 21,175 pages at the reader's four widths): nothing
moved. The beams' own stems (15 songs, preview and reader): as on tb.73. MuseSync's 24 starters: the same as on tb.74.
The reader's switch: 0 of 12,792 song-widths drawn otherwise, paged or continuous, and none after a switch. The
lyric gate: 2,676 songs, none judged otherwise. The taps: 2,556 song-layouts, none worse, none mended. (The beams, the
reader's switch, the lyric gate and the taps against tb.73's runs: their corpora are MusicXML only, which tb.74's
patches do not read otherwise.)

### 183. The Humdrum reader: a held note's words keep its length, a voice of invisible rests alone is no layer, and a bar of rest keeps the words that end it (tb.74)

MuseNote plan V3_2_0_113 (root causes RC265, RC267 and RC268, findings W239, W241 and W242). Ours: upstream's develop
has the same code.

- **The cause.** `HumdrumInput::getTimingInformation` fills a gap in a voice with a space. A null token that carries a
  direction (`!LO:TX`) is kept in the voice's list; one inside a held note starts before the note ends, and what the
  note overlaps it by is kept (`correction`), to be taken from the next gap. Where that gap was smaller than what was
  kept, the rest was dropped, and the gap to the token after it was filled with a space: with words over a held note at
  three beats or more, the measure was read back longer than it is, and everything after it late. A pass after the loop
  (for verovio-humdrum-viewer issue 124) took back a gap made too short by as much, which mends two such words only.
- **The fix.** What is left of the overlap is kept for the tokens after, and the gap is no space. Issue 124's pass, left
  with nothing to do, is gone.
- **What it changes.** A Humdrum file with words (or another layout parameter on a null token) over a held note at
  three beats or more: its measure keeps its length. Found through MuseNote's Humdrum export of Africa ("2nd", "go",
  "to time" over a whole note, read back a sixteenth longer and its last 300 notes late), whose words stand at their own
  beats since patch 180.
- **The cause (RC267).** Every voice of a staff is read into a layer, and a rest nobody sees (`ryy`) into a `<space>`,
  which the layout spaces as a note of its length: a voice of nothing but such rests spaced its measure as a voice of
  notes there would. Patch 180's hidden voice, which gives a mark where no note starts a line of its own, so spaced the
  read-back of MuseNote's Humdrum export wider than the score (Picnic's second bar 400 units further on), with a layer,
  spaces and unseen tuplets the score does not have.
- **The fix (RC267).** In a measure, a voice after the first that holds nothing but such rests (no parameter on them,
  no other data, no interpretation but a null one, a spine manipulator or a copy of its staff's tempo; what the first
  layer lends every voice, its clef and `*join`, is the first layer's, and its barlines, which a system break gives a
  parameter, are the measure's) is no layer (`isInvisibleVoice`, `convertMeasureStaff`). Its rests' lines are read for what stands on them, as a rest nobody sees in a drawn voice is
  (`processDynamics`, `processDirections`): a dynamic or a hairpin's sign is read after a line's last voice with a token.
  The lines keep their times: humlib reads them from the rhythm, rests included.
- **The cause (RC268).** A run of measures of one whole rest is folded into one rest of them (`analyzeMultiRest`), a
  measure whose rest carries words or a mark on its line kept apart; one whose words stand before its closing barline
  was folded, and its words went with its barline (patch 180 writes the words that end a measure there: Believe's last
  "D.S. al Fine").
- **The fix (RC268).** Such a measure keeps its measure, alone: neither folded into the rests before it nor taking the
  rests after it.
- **What it changes.** A Humdrum file with a voice of nothing but invisible rests in a measure: no layer of spaces, and
  its measure spaced by its notes; one with words before the barline of a measure of rest: the measure and its words.
  None of the parity corpus's 189 Humdrum inputs changes (none holds any of the three).

### 182. A tempo said before a whole-bar rest is played from its bar (tb.74)

MuseNote plan V3_2_0_113 (root cause RC256, finding W234). Ours: the ABC reader is the fork's own (tb.69).

- **The cause.** `Writer::FillLayer` gathers the tempos said before an event (`[Q:...]`) and writes them once the event's
  elements are made, each on its first element. A whole-bar rest or space (`Z`, `X`, `Z2`) is made in a branch of its
  own that leaves the loop before that: its tempo was lost, and the tune played on at the tempo before.
- **The fix.** The writing is one function (`writeTempos`), called once the event's first element is made, in every
  branch: a note's, a whole-bar rest's or multi-rest's, and a bar of spaces'.
- **What it changes.** An ABC input with a tempo before a whole-bar rest or space: its MEI holds that `<tempo>`, on the
  rest, and its MIDI plays it. Nothing else read from ABC; nothing read from another format.

### 181. A tempo at its time (tb.74)

MuseNote plan V3_2_0_113 (root cause RC198, finding W176). Ours: upstream's develop has the same code.

- **The cause.** `Tool_mei2hum::parseTempo` wrote `*MM` at its measure's start, wherever its `@tstamp` put it: read
  back, the beats before it were played at its tempo (Defying Gravity's 150 at bar 71's beat 3; 7 songs of MuseNote's
  corpus play another tempo when their Humdrum export is read back).
- **The fix.** The tempo's time is read from its `@tstamp` (beats of its staff's meter) or its `@startid`, and its
  line (`insertTempoLine`) goes before whatever stands at that time: the line of the notes that start there, or a line
  of its own (180). With no time, or at the first beat, it stays at the measure's start, after its meter, as before. At
  the measure's end or after it, it is held for the start of the next measure (`m_pendingTempo`). A tempo line inside a
  measure is written in as many voices as the notes after it (`HumGrid::addNullTokensForTempos`): written in one voice,
  the voices would be joined before it and parted again after it, and a reader gives a voice parted again inside its
  measure a space where it was joined, as long as the line before, and reads the measure back longer, the tempo at its
  end. A tempo line at a measure's start stays in one voice for each staff (patch 19).
- **What it changes.** The Humdrum export of a score with a tempo after its measure's first beat: its line at its time,
  in every voice its staves have there.

### 180. Each mark at its own time (tb.74)

MuseNote plan V3_2_0_113 (root cause RC228, widened to its class; finding W202). Ours: upstream's develop has the same
code; the chord symbols' spine is our patch 20's.

- **The cause.** Humdrum gives a line a time only where some spine starts something on it. The converter placed each
  mark its own way, and none at a time no note starts at: a chord symbol (`parseHarm`) on a line of null tokens, which
  a reader spaces evenly between the lines around it (Picnic's Dm7, beat 3 of a dotted half, read back at 2.5); a
  dynamic (`parseDynam`) at the next note that starts, or the measure's last, and left out where one stood there
  already; words (`parseDir`) at the note before them; a hairpin (`processHairpin`) at the first note at or after each
  end, the end in a later measure timed from the measure it starts in (its first note), and its beats counted in the
  last staff's meter. In MuseNote's corpus, read back from the Humdrum export: 1,446 marks in 487 songs at another
  time (1,176 chord symbols, 188 words, 74 hairpins and their ends, 5 tempos, 3 dynamics).
- **The fix.** One placement (`sliceAtTime`): a mark's time from its `@tstamp` (`timeOfBeat`: exactly the time of the
  notes that start there, else the nearest fraction with a denominator up to 2520), on the line of the notes and rests
  that start there; where none starts there, a line of its own. A line where none of the mark's staff's notes or rests
  starts is given its time by a voice of that staff in that measure (`addHiddenVoices`, once every mark is placed):
  invisible rests (`ryy`) from the measure's start to each such time and on to its end, as humlib's own converters fill
  a gap; the grid splits the spine for it and joins it again. Each rest is of a length notes are written in
  (`hiddenRests`): whole notes, halves, quarters and so on, the longest first; around a time that is no sum of such
  lengths (a third or a fifteenth of a beat), from the time before it that is one to the time after it, every rest is a
  power of two of the one length all those times are whole numbers of, a tuplet's. (A reader takes two rests of lengths
  no note is written in, "16%11" then "6...", into one tuplet, the second with no length of its own, and reads the
  measure back longer.) Words stand over the staff's first voice, as before; at the measure's end, before its barline,
  which a reader gives them to (they went to its last note). A layout line is written in as many voices as the line its
  parameters go to (`HumGrid::addNullTokensForLayoutComments`): a reader gives them to the next token of their spine that
  is data, a barline or an interpretation, a spine manipulator among them, so words before the line that parts the
  voices for a hidden voice went to the parting, with no time (it was made as wide as the notes around it only where
  those were as wide on both sides). A hairpin's end that falls at its measure's end closes on the measure's last line
  with its sign doubled (`[[`, `]]`: at that line's end); its beats are its own staff's. A hairpin's signs are written
  once every line is made (`writeHairpins`), and so is a chord symbol at its measure's end (`writeHarmsAtEnds`), on the
  measure's last line: the hidden voices add lines, after the one that was last when the marks were read.
  `parseMeasure` places its dynamics, tempos and words once its notes and its length are known.
- **What it changes.** The Humdrum export of a score with a mark at a time none of its staff's notes starts at (each
  such measure gains a hidden voice of rests, in a tuplet's lengths where a mark stands at a third or a fifteenth of a
  beat, and the mark its own line; Verovio's reader reads such a voice as no layer since patch 183), with words at a
  measure's end (before its barline now), or with words on a line where a staff's voices part (the parting now before
  them). A mark where a note starts stays on that note's line, and no voice is added.
- **Left as it was.** A mark before its measure's first beat, or after its end, stands where it stood (words on the last
  note, a dynamic on the first or last). A chord symbol at its measure's end or after it stands on the measure's last
  line, the nearest Humdrum has (RC266, W240: a limit of the format, which MuseNote's export gate names).

### 179. A staff's own change after its barline (tb.74)

MuseNote plan V3_2_0_113 (root cause RC221, finding W196). Ours: upstream's develop has the same code.

- **The cause.** A `<staffDef>` in a section's `<scoreDef>` (one staff's own change: its meter, key or clef) went to
  `parseStaffDef`, which took it for the staff's first definition: the staff went back to what the score said, and all
  of it (label, clef, key, meter, tempo) was written into the measure before, ahead of its barline ("Need to store in
  next measure (fix later)"), with the score's first label for a staff the change names none for. A reader took the
  new meter for the measure that had ended, and the label for another part's.
- **The fix.** A staffDef after the score's start fills a copy of the staff's own state (its transposition kept, for a
  key) with what it says, and only that is held for the measure that comes next (`m_pendingStaffDefs`), as a change for
  the whole score is; `parseMeasure` writes it after the barline, in that staff's spine. A label only where the staff
  is given another one.
- **What it changes.** The Humdrum export of a score where one staff changes its meter, key or clef alone.

### 178. The last line takes the file's last spines (tb.74)

MuseNote plan V3_2_0_113 (root cause RC258, finding W155). Ours: upstream's develop has the same code.

- **The cause.** `HumGrid::insertDataTerminationLine` counted the staves it ends on the first measure's last line,
  presuming it has spines. A system break before the first measure (`<sb/>`, `!!LO:LB`) is a global line there: the
  file ended with one `*-` whatever its spines, and was refused when read back (its start's `*MM120`, patch 131's, was
  lost with it: that reads the file again).
- **The fix.** They are counted on the last line that has spines (`GridSlice::hasSpines`).
- **What it changes.** The Humdrum export of a score with a system or page break before its first measure.

**Gate of tb.74** (patches 178 to 183, MuseNote plan V3_2_0_113 and its amendments 1 and 2, on tb.73; built and gated
on tb.72 first, 2026-12-01 and 02). Native: the suite, 675 cases (260,609 assertions), and under ASan,
integer-divide-by-zero and signed-integer-overflow 674 (260,592), no report; `test_tb74_humdrum_export_engine.cpp`,
`test_tb74_abc_tempo_engine.cpp` and `test_tb74_humdrum_reader_engine.cpp` fail on tb.73 for their own causes, and
each of 27 breaks (each part of each patch undone in turn) fails its own cases; `test_mei_to_humdrum_engine.cpp`'s cases that held the old placements were judged again (a chord symbol on a
line of nulls, a dynamic on the next note, words on the note before them or on the measure's last note, hidden rests of
one length a stretch). Parity against tb.73: 26,951 outputs, none differ (seeded ids 3,788 of 3,788; every input reads
back from its MEI, 4,182): no input is read through the converter, no ABC input has a tempo before a whole-bar rest,
and none of the 189 Humdrum inputs has words at three beats of a held note, a voice of invisible rests alone or words
before the barline of a bar of rest. The locator: no failure. MuseSync's 24 starters: the same. The frozen ABC readers:
194 files, the same. MuseNote's export gate (the same export code on tb.73 and tb.74, every format; the Humdrum export's
marks judged from now on): its Humdrum read-back's moved marks 1,446 in 487 songs on tb.73, none on tb.74 (60 chord
symbols at their bar's end, in 23 songs, named apart: RC266); its tempo aspect 7 songs to none; nothing played worse in
any format; MusicXML and ABC as on tb.73. Its census against tb.73, each change traced: words kept where tb.73 lost them
before a line that parts the voices (American Pie, Your Song); words at a bar's end read back as a reader writes a
barline's text (right-aligned: Boum, Don't Know Why, Wild World, Brown Eyed Girl); In Dreams' tempo read back (as
`@midi.bpm`, the score's `@mm`); and 9 songs (26 bars) whose own voice of nothing but spaces is read back as nothing,
as every voice of invisible rests alone (RC267). The gate's first runs on tb.73 failed and found what patches 180, 181
and 183 now hold: a tempo line inside a measure in one voice (a reader gave the voice parted again a space: 3 songs
played late), hidden rests of lengths no note is written in (14), words before a line that parts the voices, a
hairpin's end at a measure's end before the hidden voice's lines, the reader's lost overlap (Africa), its spaces for a
voice of invisible rests (the read-back spaced wider: about 900 songs), and its fold of a bar of rest with words before
its barline (2).

### 177. A note two beams over a barline hold takes the stem of the beam beginning last (tb.73)

MuseNote plan V3_2_0_109, amendment 2 (root cause RC259, finding W236). Ours: it mends our patch 175 (tb.72).

- **The cause.** A note may stand under two beamSpans: a file's beams that begin twice before they end (Killing Me
  Softly's bars 15 to 24 and 17 to 24, over the short beams of bars 19 to 22). A stem meets one beam only: it takes
  the lengths of the segment computed last (`BeamSpanSegment::CalcBeam`). Before tb.72, `View::DrawMeasureChildren`
  computed the segments of the beamSpans a bar holds before drawing it, so a beam beginning on a line won its notes
  from one continuing from a line before. Patch 175's `CalcBeamSpanSegments` computes the line's own beamSpans first
  and the continuing ones after: a continuing beam won the shared notes, and the line's own beam was drawn from its
  own computation, its stems off it (MuseNote's app check of tb.72: Killing Me Softly's library preview). Which beam
  won depended on where the lines break.
- **The fix.** `CalcBeamSpanSegments` computes the continuing beamSpans first, then those the line's bars hold: the
  order the beams begin (a staff lists the spanning elements from earlier bars in the order the file gives them,
  `PrepareStaffCurrentTimeSpanningFunctor`). So the beam beginning last, the inner of two the file nests, wins its
  notes wherever the lines break. Patch 175's computing before the line, and its freeing, are kept.
- **What it changes.** The stems of notes two beamSpans hold where the outer beam continues from a line before: drawn
  to the inner beam, as before tb.72, and with them the room the layout gives the line (in 4 of MuseNote's songs, page
  1's height as on tb.71). No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** In a nest, the outer beam has no stems where the inner one holds the notes: a stem meets one
  beam. A beamSpan the MusicXML reader opens and never closes: nothing drawn.

**Gate of tb.73** (patch 177, MuseNote plan V3_2_0_109's amendment 2, on tb.72, 2026-12-01). Native: the suite, 645
cases (260,073 assertions), and under ASan, integer-divide-by-zero and signed-integer-overflow 644 (260,056), no report;
`test_tb73_beam_stems_engine.cpp`'s two cases (each beam's own stems, by note: within its x, the tip on the beam, one
offset): on tb.72 the first fails, on tb.70 and tb.73 both pass; each of three breaks fails its cases (tb.72's order;
the continuing beamSpans, or the line's own, not computed before the line); RC255's case and these under
`leaks --atExit`: no leak. Render history, every song of MuseNote's corpus (3,198) at its reader's four widths (21,175
pages), each page drawn twice with boxes on and twice off: no box moves, no second drawing differs, and the boxes-off
drawing is the boxes-on one without its boxes. Parity against tb.72: 26,951 outputs, 7 SVGs differ and nothing else
(seeded ids 3,788 of 3,788; every input reads back from its MEI, 4,182); against tb.71 those 7 differ only as tb.72
declared (boxes of elements drawn in parts, stems' first drawing), page 1's heights as on tb.71. tb.72's gate put page
1's lines at other heights in 5 songs down to patch 175 alone: in 4 of them it was this cause; in the fifth (Misty), 2
ties drawn above their notes, away from their start notes' stems as drawn (175's, kept). Against tb.71 whole: 3,295 SVGs
differ, every change of tb.72's kinds, its changes of beams, notes' and staves' boxes gone, and Misty's 2 ties. The
reader's switch: every song drawn as loaded. The lyric gate: no song judged otherwise than on tb.72. MuseSync's 24
starters: the same. The taps of MuseNote's V3_2_0_92: none worse, none mended. Each beamSpan's own stems over MuseNote's
15 songs that have them: none meets none of its stems (tb.72: 14 in the preview, 12 in the reader), and 96 of 152 in the
preview and 110 of 185 in the reader meet all (tb.72: 82 and 83).

### 176. A syllable is boxed as it is drawn (tb.72)

MuseNote plan V3_2_0_109 (root cause RC203, finding W182). Ours: the ink bounds are our port of a09acec80 (tb.61);
upstream's develop has the same measure.

- **The cause.** A syllable is drawn with its vertical box deactivated (lyric lines are spaced by the staff alignment),
  and the SVG writer takes its box's height from ink bounds `View::DrawSyl` stores. It measured the syllable's text with
  `DeviceContext::GetTextExtent` in the text font: each `_` as the font's underscore (Times at the lyric size, 405: 50
  units below the baseline). `View::DrawLyricString` draws each `_` as the elision glyph in the music font at the music
  size (Bravura U+E551 at 720: 103 below). So a syllable drawn only as the mark was boxed over half of it (step 1: 135 in
  10 songs; 187 with words and a mark, in 41). And a syllable with `@con="b"` draws the mark after its text with its box
  drawing deactivated, so that lyric spacing does not count it twice: an empty syllable so (an elision written between
  empty texts, The Girl From Ipanema's) had no extent and no box.
- **The fix.** `View::GetLyricStringExtent` measures a lyric string as `DrawLyricString` draws it: the text up to each
  `_` in the current font, each `_` as the elision glyph at the music size. With `lyricElision: unicode` the undertie is
  drawn in the text, and the text font's metrics lack it (the engine measures it as an `o`, above the line): the
  underscore stands for it, below the line, as before. `DrawSyl` stores the text's ink bounds so, and a connector's
  mark's bounds after the text (`Syl::SetDrawingConnectorInkBounds`, the mark measured as the string `_`). The SVG
  writer boxes a syllable over its text and its mark; its text's box covers its text, the marks it draws included.
- **What it changes.** The boxes of syllables that draw an elision mark, in the SVG only. No layout: lyric spacing
  does not read them. No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** Lyric spacing; the undertie's measure in unicode mode.

**Gate of tb.72** (patches 174 to 176, MuseNote plan V3_2_0_109 and its amendment 1, on tb.71; built and gated on
tb.70 first, then rebased, the same diff, 2026-11-30 and 12-01). Native: the suite, 643 cases (257,349 assertions),
and under ASan, integer-divide-by-zero and signed-integer-overflow 642 (257,332), no report;
`test_tb72_boxes_renders_engine.cpp`'s nine cases: eight fail on tb.70, 63 assertions, and the ninth (RC255) runs
under macOS's `leaks --atExit`, 630 leaks on tb.70 and none on tb.72; each of the 20 parts undone fails a case of its
fix (`DrawBeamSpan` drawing only is neutral: undone, it computes the same again). Render history, every song of
MuseNote's corpus (3,198) at its reader's four widths (21,175 pages), each page drawn twice with boxes on and twice
off: no box moves, no second drawing differs, and the boxes-off drawing is the boxes-on one without its boxes (tb.70,
on 1,066 of the songs: boxes moved in 387 song-widths). Under ASan, 319 songs' pages drawn in order, reversed and in
order again: no report. Parity against tb.71: 26,951 outputs, 3,295 SVGs differ and nothing else (seeded ids 3,788 of
3,788; every input reads back from its MEI, 4,182): boxes of elements drawn in parts (174), stems, beams and their
boxes (175), syllables' boxes (176); in 5 songs with beams over barlines, page 1's lines drawn at other heights, 175
alone. The reader's switch: every song drawn as loaded. The locator gate: 0 failures. MuseSync's 24 starters: the
same. The lyric gate: no song with more or fewer words over each other. The taps of MuseNote's V3_2_0_92: none worse.

### 175. A beam over a barline is computed before its line's stems are drawn, and the coordinates it adds are its own (tb.72)

MuseNote plan V3_2_0_109 (root causes RC252 and RC255, findings W180 and W232, the latter by amendment 1). Ours:
upstream's develop has the same code.

- **The cause, RC252.** A beam over a barline (`beamSpan`) sets its notes' stem lengths when its segment for a line is
  computed (`BeamSpanSegment::CalcBeam`). `View::DrawMeasureChildren` computed, before a bar's staves were drawn, the
  segments of the beamSpans that bar holds, on their own line, from the coordinates the drawing before had left (no
  reset, none taken again from the beamSpan). A segment on a later line was computed only by `View::DrawBeamSpan`, at
  that line's end, after its stems were drawn. So each drawing drew those stems at the lengths the drawing before had
  set, and the beam as computed then. With boxes on, `Page::LayOut` ends with a drawing for the boxes, so the first SVG
  had the layout's final lengths; with boxes off (MuseNote's library previews), the first SVG drew the lengths of the
  layout's last drawing, made before `AdjustYPos` and `AlignSystems` moved the lines (step 1: Killing Me Softly, 52
  stems at five sizes, each a unit off its beam, every one on a later line of its beamSpan; the case's beam over a whole
  line: 180 to 630 units off, at every width).
- **The cause, RC255.** `BeamSpanSegment::AppendSpanningCoordinates` stretches a segment that crosses a line to the
  line's end or start with one or two coordinates, `new BeamElementCoord` copies of its first or last, and nothing
  freed them: `BeamSegment::Reset` and its destructor empty the list (`ClearCoordRefs`, whose comment said it deletes),
  and delete none. Each drawing of such a segment leaked them (the case under `leaks --atExit`: 630 leaks on tb.70).
- **The fix.** `View::DrawSystem` computes, before its bars, every segment the line draws, as `DrawBeamSpan` computed
  it: reset, its coordinates taken from the beamSpan, the beam computed, the stretching coordinates added. It finds the
  beamSpans where the line's drawing list does: in its bars, and in its staves' spanning elements
  (`Staff::m_timeSpanningElements`, which hold those from a line before too). `DrawBeamSpan` only draws a segment so
  computed, and `DrawMeasureChildren` no longer computes (run again on the computed coordinates, it took the stretching
  ones back to their notes). The segment owns the coordinates it adds (`m_spanningCoords`), freed when they are added
  again and with the segment; `ClearCoordRefs`' comment says what it does.
- **What it changes.** The stems of beams over a barline on a page's first drawing with boxes off: each drawing draws
  them at the lengths it computes, the layout's own drawings included. No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** `AdjustCrossStaffYPosFunctor` still computes a line's segments again, after `AdjustYPos`, on the
  coordinates the last drawing left; the drawing after computes them anew.

### 174. Each part of an element drawn in parts is boxed when it is drawn (tb.72)

MuseNote plan V3_2_0_109 (root cause RC251, finding W92). Ours: upstream's develop has the same code.

- **The cause.** `View::DrawControlElement` opens the group of a tie, slur, phrase, hairpin, octave, gliss, lv,
  bracketSpan, beamSpan, score annotation or pitch inflection in its start bar, and closed it at once with its box
  (`SvgDeviceContext::EndGraphic` writes a floating element's box from its current positioner). Its parts are drawn
  later, at their lines' ends (`View::DrawTimeSpanningElement`): the first into that placeholder, closed with
  `EndResumedGraphic`, which writes no box; each later one in a group of its own, with its box. So the first part's box
  was whatever positioner the element's last drawing had left current: its last part's on another line, one on another
  page, one from before the page was laid out as drawn (step 1: 4,382 of 4,382 elements drawn in parts on round 2's
  pages, in 1,752 songs; Alabama Jubilee's tie drawn at x 7,524 boxed at the next line's x 663). An ending (a volta)
  is drawn in parts the same way, its placeholder opened by `View::DrawSystemElement` and its parts drawn by
  `View::DrawEnding` (found by the plan's render-history gate: on the patched engine before it, only endings' boxes
  still moved from a page's first drawing to its second, 63 song-widths in 60 songs).
- **The fix.** The placeholder closes with no box (no view, as the SVG writer closes its own box groups), and each
  function that draws a part closes its group with `EndGraphic` either way: a part drawn into the placeholder writes
  its box there, from the positioner `DrawTimeSpanningElement` set for it just before. An ending likewise
  (`DrawSystemElement`'s placeholder, `DrawEnding`'s close). An element drawn on several
  staves has a box for each staff's first part in its placeholder, as each later part has its own group and box. A
  dir's, dynam's, tempo's, pedal's, trill's, figure's or syllable's extender still ends with `EndResumedGraphic`: their
  groups were drawn, and boxed, by their own functions.
- **What it changes.** The first parts' boxes of elements drawn in parts, and the box of an element never drawn (none
  now; a stale one before). The SVG only, its groups and ids kept. No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** `DrawControlElement`'s list names FIGURE, which is `F`, a text element and never a control
  element: inert, as before. An ending drawn over several staff groups is boxed, in each part, over its last group's
  bracket, as its later parts were.

### 173. A meter change in the voice it is said in (tb.71)

MuseNote plan V3_2_0_110 (root cause RC220, finding W195). Ours: the fork's own ABC reader (patch 58; upstream's is
another).

- **The cause.** The writer held one meter for the tune, and a meter said in any voice went into the bar's `scoreDef`,
  for every staff (its comment: "what changes at the bar's start, for every staff: the meter"). An inline field is the
  voice's it is written in, and "should be repeated in every voice to which" it applies (ABC 2.1, 7.3). A score whose
  part 2 alone changes meter, exported to ABC (the change in voice 2 alone) and opened again, had it in every part.
- **The fix.** The writer keeps each voice's meter (`m_meters`). A meter said in one voice is its staff's: a `staffDef`
  in the bar's `scoreDef`, as the MusicXML reader writes a part's own change, and every voice of that staff takes it.
  Said alike in every voice, it is the score's, as before. A voice's meter times its unseen whole bars and its bar's
  end (patch 170).
- **Output change.** None for a file that repeats its changes in every voice, as MuseNote's exports do (the 15 of the
  catalog's exports with a change, and every multi-voice ABC input of the parity set: none says one in one voice
  only). Parity against tb.70: no output of it differs (one `scoreDef` of The Night Has A Thousand Eyes' reading
  differs, by its generated id only: patch 171's).
- **Limit (upstream's).** The engine aligns a measure's timestamps by one meter, its last layer's
  (`AlignHorizontallyFunctor::VisitMeasureEnd`: "this will not work with different time signature"): a mark at the end
  of a bar whose staves hold meters of other units is placed by that one.
- **Guards.** `test_tb71_abc_reader_engine.cpp` (MuseNote's corelib), RC220's case: a change in voice 1 alone is staff
  1's `staffDef`, and staff 2 keeps its meter; must not change: the change in every voice is the `scoreDef`'s; a tune
  of one voice. Each of the three parts undone fails a case: two RC220's, and the voices' meters not taken RC230's,
  as a bar's end is timed by its voice's meter.

**Gate of tb.71** (patches 170 to 173, MuseNote plan V3_2_0_110, on tb.70; built and gated on tb.69 first, then
rebased, 2026-11-30). Native: the suite, 634 cases (115,367 assertions), and under ASan, integer-divide-by-zero and
signed-integer-overflow 633 (115,350), no report; `test_tb71_abc_reader_engine.cpp`'s four cases fail on tb.69's
reader, 26 assertions, and each of the 15 parts undone fails a case of its fix (the same patches, on tb.69). Parity
against tb.70: 26,951 outputs, 13 differ, every one the MEI reading of one of MuseNote's ABC exports (patches 170 and
171, above); seeded ids 3,788 of 3,788; every input reads back from its MEI (4,182). The locator gate: 0 failures
(12,609 of the ABC inputs' 13,395 generated ids kept). MuseSync's 24 starters: the same. The frozen ABC reader's MEI
of the 194 ABC inputs: the same. MuseNote's export gate, its export code on tb.70 and tb.71: no song-aspect worse; the
live songs' ABC exports read by the engine: other texts 260 → 35 (the rest the files': elisions, W223, W225).

**Upstream status**: not offered.

### 172. The header's tempo before the first bar's own (tb.71)

MuseNote plan V3_2_0_110 (root cause RC246, finding W222). Ours: the fork's own ABC reader.

- **The cause.** The header's tempo (`Q:`) was written into the first measure after the first bar's own tempos, both
  at the tune's start. Of two tempos at one time the engine plays the later in the document
  (`InitMaxMeasureDurationFunctor::VisitTempo`, `Measure::AddTempo`), so a tempo said before the first note
  (`[Q:]`) lost to the header's: Cello Suite No. 1's ABC export, `Q: 80` then `[Q: 72]` (its file gives both), played
  at 80 where the song plays 72.
- **The fix.** The header's tempo goes before the first bar's own tempos; where the bar has none, after its staves, as
  before.
- **Output change.** The child order of the first measure, and the tempo played, of a tune that has both. Parity
  against tb.70: none (no ABC input of the parity set gives both); in MuseNote's export gate, Cello Suite No. 1's ABC
  export plays 72, its song's tempo (it played 80).
- **Guards.** `test_tb71_abc_reader_engine.cpp`, RC246's case: the header's `Q:1/4=80` with `[Q:1/4=72]` before the
  first note plays 72 from the start; must not change: the header's alone plays 80; a later `[Q:]` plays from where
  it stands. Undone, it fails its case.

**Upstream status**: not offered.

### 171. A voice's line of music begins where it first stands on a line, and its words count from there (tb.71)

MuseNote plan V3_2_0_110 (root cause RC233, finding W207). Ours: the fork's own ABC reader.

- **The cause.** `|` in a line of words "advances to the next bar" (ABC 2.1, 5.1). Before any syllable was set, the
  reader counted it from the bar of the line's first note: under a line of music that begins with bars of rests
  (`Z | Z | z2 G,B, |` with `w:  |  | E-ven`), the words came a bar or more late, and those past the line's end were
  lost. And only the voice a line began in was begun: a voice that went on in a line after another
  (`[V:2] E4 | F4 | [V:1] C4 | D4 |`) kept the notes of that line, and the words under its next line were set from
  them. A line of symbols follows the alignment rules of lyrics (4.15); it let a `|` before its first symbol, or one
  that passed no note, go unheard.
- **The fix.** A line of music begins for each voice where it first stands on a line of the file, at the line's start
  or at an inline `[V:]` (`BeginLine`, once a line): its notes from there, the bar it is in (`m_lineBar`), its verses
  from the first. A line of words counts its bar lines from that bar until a syllable is set. A line of symbols keeps
  a bar of its own: the line's first, then each note passed and each `|`.
- **Output change.** The syllables of a line whose words begin with `|` under bars of rests, and of a voice that went
  on in a line after another. Parity against tb.70: the readings of 7 of MuseNote's ABC exports (Circle Of Life, Don't
  Speak, Fly Away, Imagine, Nikita, The Night Has A Thousand Eyes, Yellow Submarine): their syllables in their bars,
  and the generated ids after a syllable now set moved by one. The live songs' ABC exports read by the engine: words
  in the same bars as their songs 1,806 → 2,037, a bar late 7 → 0.
- **Guards.** `test_tb71_abc_reader_engine.cpp`, RC233's case: words under two bars of rests, and under one; a voice
  that went on in a line after another; symbols that begin with `|`, pass a bar of rests, or a bar with none; must
  not change: `|` first under a first bar of notes, words and symbols that begin with a syllable or a symbol, a line
  that goes back to a voice, a line that goes on in another voice. Each of the five parts undone fails its case.

**Upstream status**: not offered.

### 170. What a bar line carries stands at the bar's end (tb.71)

MuseNote plan V3_2_0_110 (root cause RC230, finding W204). Ours: the fork's own ABC reader. It refines patch 73.

- **The cause.** Decorations "may be applied to notes, rests, note groups, and bar lines", one to be typeset between
  notes goes on the spacer `y` (ABC 2.1, 4.14), and an annotation stands by "the following note, rest or bar line"
  (4.19). Since patch 73 a bar line's decorations were the bar's last event's, drawn at that event's start
  (`!D.S.!|`: the D.S. at the last note, not at the bar line); a chord symbol or an annotation before a bar line
  (`"G7"y |`, `"^text" |`) waited for the next bar's first note, and one before the tune's last bar line was lost.
- **The fix.** What waits for a note when a bar line comes is the bar's (`m_endMarks`, `m_endTexts`) and is written at
  the bar's end by its time: `@tstamp` = the bar's time in its meter's beats plus 1 (`BarEnd`: the events' lengths as
  the layer lays them out, a tuplet's in the tuplet's time, a whole bar's rest the meter's), `@staff` = the voice's,
  as the MusicXML reader writes a direction after a bar's last note. So stand a jump or a sign, a fermata, a breath
  mark, a dynamic, a hairpin's start, a chord symbol and an annotation; a hairpin or a trill's line ends there by
  `@tstamp2`, counted in measures from its start. A decoration that is a note's own (an articulation, an ornament, a
  fingering, a bowing) stays on the bar's last event, and a bar line that closes no music passes it all on to the next
  note, as since patch 73. The order of play reads a jump by its measure, which stays the same.
- **Output change.** Those marks of a file read from ABC, by their time at their bar's end. Parity against tb.70: the
  readings of 12 of MuseNote's ABC exports: each chord symbol written before a bar line at its bar's end by its time,
  and Don't Speak's after its last note kept (it was lost). In MuseNote's export gate, the ABC exports' marks read
  back on their bar's last event, 757 in 419 songs, are none.
- **Guards.** `test_tb71_abc_reader_engine.cpp`, RC230's case: a jump, a To Coda, a Fine at the tune's end, a breath,
  a fermata, a dynamic, a chord symbol on a spacer (and at the tune's end), an annotation, each at its bar's end; the
  end of a pickup, of a bar of 6/8, of a bar with a triplet, of a bar after a change of meter; a hairpin and a trill's
  line ended at a bar line, in their own measure and the next; must not change: a staccato before a bar line on the
  last note, a mark before a note on its note, a bar line that closes no music. `test_midi_document_engine.cpp`: the
  chord symbol written after a tune's last note, with no bar line, is the tune's last bar's, at its end (it was lost).
  Each of the six parts undone fails its case.

**Upstream status**: not offered.

### 169. A staff the file hides in every measure of a line is left out of it (tb.70)

MuseNote plan V3_2_0_108, amendment 3 (root cause RC249, finding W221). Ours: upstream's develop has the same code
(aaf87149d, 2026-11-27).

- **The cause.** A staff hidden in a measure (MEI `staff@visible="false"`; the MusicXML reader writes it for a
  `<staff-details print-object="no">`, 162) is drawn there in an SVG group the viewer hides (`visibility="hidden"`) and
  laid out as any other: a staff the file hides in every measure of a line kept its room, and its brace or bracket
  spanned it (MuseNote's V107 check: a piano part's lower staff hidden from its first measure, an empty gap under its
  upper staff, the brace over both). Verovio leaves a staff out of a line (`ScoreDefOptimizeFunctor`: its staffDef
  hidden in the line's drawing scoreDef, so no room, not drawn, no group symbol over it) only for the condense option,
  which by default condenses a score of more than one group symbol and never its first line; and it counted a hidden
  staff's notes, clef changes, fermatas and tempi as content to show.
- **The fix.** A measure where the file hides the staff draws nothing there. The functor runs whenever the file hides
  a staff (`Doc::HasHiddenStaff`), the condense option or not (`ScoreDefOptimizeFunctor::SetCondense`,
  `SetHasHiddenStaff`): a staff the file hides in every measure of a line is left out of it; a staff the file shows in
  a measure of it is shown (a condensed line: as before, where it has content). An instrument's staves are shown
  together (upstream's rule) but for those the file hides in every measure of the line. A line not condensed is not
  marked as optimized (no system divider). A brace over the one staff a line draws of a group of several, the others
  left out of it, is not drawn (`View::DrawGrpSym`; the owner's choice for MuseNote, 2026-11-29): it would join
  nothing, and over one staff it is drawn small and pinched. A group of one staff keeps its brace (725 of MuseNote's
  corpus files brace a one-staff part); a bracket, a square bracket and a line are drawn as before.
- **What it changes.** A score that hides a staff in every measure of a line: that line without it, shorter, its
  group symbols over the staves drawn, and the pages holding more lines; a line condensing leaves one staff of a braced
  group draws no brace. No song of MuseNote's catalog hides a staff.
  A document that hides no staff is laid out exactly as before. The SVG and the page count only. No MEI, MIDI,
  timemap, pitch map or id.
- **Left as it was.** A staff the file hides in some measures of a line: kept, the viewer hiding it there. MusicXML's
  `print-spacing="yes"` beside `print-object="no"` (a cutaway score, its room kept) is not read, and the MEI does not
  tell the two apart (exporters write `print-object="no"` alone for hidden empty staves). Breaks none: no line is
  optimized, as for condense. A hidden staff's notes keep their horizontal room.

**Gate of tb.70** (patches 163 to 169, MuseNote plan V3_2_0_108 and its amendments 1 to 3, on tb.69). Native: the
suite, 630 cases (115,043 assertions), and under ASan, integer-divide-by-zero and signed-integer-overflow 629 (115,026),
no report; `test_tb70_line_ends_engine.cpp`'s 20 cases fail on tb.69 but RC253's (this plan's own regression), and each
part of each patch undone fails its own case. Parity against tb.69: 26,741 outputs, 318 differ, every one an SVG of a
song with a direction (317), chord symbols (301) or several staves (3); no MEI, MIDI, timemap, pitch map or id. The
Debug engine over 3,612 inputs: no failure. MuseNote's reader's switch (paged, continuous, paged again): every song at
its four widths drawn as loaded. Its chord gate (2,988 songs and 540 corrected, 16 layouts): none over another; past
the line's end 510 in 73 songs → 408 in 33; set smaller 286 → 581, at two fifths 15 → 143. Its lyric gate: no song with
more words over each other. Its taps: none broken. Render time: +0.6 % in the median of three alternated passes (−0.2 % summed), within the spread.

### 168. An element wholly left of what the staff drew at the alignment before is laid out too (tb.70)

MuseNote plan V3_2_0_108, amendment 3 (root cause RC248, finding W219). Ours: upstream's develop has the same code
(aaf87149d, 2026-11-27).

- **The cause.** `AdjustXPosFunctor::CalculateXPosOffset` moves an alignment right as far as each element of it must
  go to clear the elements the staff drew at the alignment before (`RectRightOverlap`: beside a note, an accidental by
  its cut-outs and only where the two meet vertically). It skipped an element whose box does not meet the other's
  horizontally on either side (`HorizontalContentOverlap`): one wholly right of it clears it, but one wholly left of it
  does not, and the alignment only moves right. An element laid out before another element of the same alignment (or,
  since 163, another staff's) moved it was carried onto the box it had been left of, unchecked: a chord's leftmost
  accidental column, wider than the room before the chord (a D eighth, then a chord of four sharps: the D's sharp
  checked at 1,717..1,858 against the D at 1,973..2,199, skipped, then moved 402 units by the F's sharp, onto the D;
  12 sharps over a note at the case's 11 layouts on tb.69). The elements' order decided it: two staves each with such a
  chord were laid out 170 units apart with the staves swapped (the first measure ending 5,476 or 5,646 units in).
- **The fix.** Only an element wholly right of the box is skipped. One wholly left of it is moved as one meeting it is
  (`RectRightOverlap` measures the box's right against the element's left: the move takes it past the box).
- **What it changes.** Where an element of an alignment lay left of an element of the alignment before, meeting it
  vertically: the alignment moves on past it, its measure wider. No song of MuseNote's corpus (3,198 songs, in its
  editor's 900 tile, at its reader's 1000 and on one line) changes. The SVG and the page count only. No MEI, MIDI,
  timemap, pitch map or id.
- **Left as it was.** Upstream's overlaps themselves: the cut-outs, the margins, a note beside a note at its standard
  spacing.

### 167. The spacing estimate reads the widths the line breaker counted (tb.70)

MuseNote plan V3_2_0_108, amendment 2 (root cause RC244, finding W220). Ours: 153 is ours.

- **The cause.** `Doc::CastOffDocBase` stores each line's widths for the spacing estimate (153,
  `System::EstimateJustificationRatio`) from its measures as `AlignMeasuresFunctor` sums them
  (`StoreCastOffSystemWidths`): their widths and justifiable widths as last laid out. On a load those are the one-line
  layout's, which the line breaker counts. On a re-layout through the layout cache (`LayOutHorizontallyWithCache(true)`:
  MuseNote's editor zooms so) they are the page layout's before, stretched and with its line starts: a line of one
  measure at MuseNote's reader's 1000 read 8,342 justifiable units and 658 not, instead of 2,940 and 13. The estimate
  compressed the line's notes, to its floor (2,596 units drawn instead of 7,616), and justification stretched them
  back: a line spaced otherwise than a load at that width, a score's last line (not justified) drawn compressed. tb.68
  the same.
- **The fix.** A measure with a cached horizontal layout gives the widths the breaker counted: its cached width (the
  difference from its current one summed, `m_countedWidthDelta`, into the line's width) and its cached barlines for
  the justifiable width (`Measure::m_cachedLeftBarLineXRel`, cached now beside 159's right one). The measures' places
  are left as they are.
- **What it changes.** A re-layout through the cache: each line spaced as a load's at that width. A load: nothing (the
  cache holds the widths as laid out). The SVG only. No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** The estimate's rule and its floor (153).

### 166. A run of measures held for what overhangs them is broken where it cannot begin a line together (tb.70)

MuseNote plan V3_2_0_108, amendment 1 (root cause RC214, its second way; finding W218). Ours: upstream holds a
measure whose control events overhang it with the next measure, and never checks that they fit; 151 is ours.

- **The cause.** `CastOffSystemsFunctor::VisitMeasure` holds a measure whose control events (dir, dynam, tempo) run
  more than 5 units past its barline, to begin a line with the next measure. Patch 151 checks that the measures held
  and the next one fit a line together, but only when the next one is not held: while held measures follow each
  other, the run grew unchecked, and it was set on one line however wide, the line squeezed (MuseNote's Cinnamon
  Girl, measures 4 and 5: 1,110 units wider than the page at its reader's 1000 even without their overhang; in
  MuseNote's catalog 3 lines at the reader's 1000 and 4 in its editor's 900 tile).
- **The fix.** The measures held and the measure met must fit a line together, the line beginning with them: 151's
  check, now made before the measure met is held too (`heldFit`). A measure is held only while they do; where they do
  not, the line breaks there as at any measure, the measures held take a line alone (151's way), and this one begins
  the next. Where the measure met is not held, nothing changes: 151's check, computed once.
- **What it changes.** Where lines break in a score of consecutive measures held for their overhangs, where the run
  would not fit a line: the SVG and the page count only. No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** Upstream's rule of 5 units, and a run that fits: it begins a line with the next measure, as
  before. A line may still hold a run whose last measure ends it, its overhang as far as the line has room (164).
  Where the current line could have taken the run and the held measure together but a new line could not (a line
  whose start is narrower than a new line's), the current line closes before the run: one line less full, none wider.

### 165. A line no break can shorten keeps its chord symbols inside it (tb.70)

MuseNote plan V3_2_0_108 (root cause RC211, its first way; finding W212). Ours: 158 is ours.

- **The cause.** A line the breaker counts wider than the page (one measure, or measures held together, which no break
  can shorten) is squeezed (`JustifyXFunctor`). `Page::FitHorizontally` (154, 158) lays a line out again where the
  squeeze would bring words or harms too close, but judged harms only against each other: the line's last harm, its
  room past the last barline made by `AdjustHarmGrpsSpacingFunctor` (156, 159), was squeezed past the line's end
  (MuseNote's chord gate on tb.68: 107 harms in 45 songs, in its 16 layouts).
- **The fix.** The breaker marks a line it counts wider than the page where the line closes
  (`System::m_castOffOverfull`, in `CastOffSystemsFunctor::CountOverflowRoom`). On such a line `FitHorizontally` judges
  each harm against the line's last barline as well (`SafeHarmEndRatio`: a harm keeps its place by its start, its
  width stays): its notes laid out tighter first, as 154 does, then its harms set smaller together, by as much as the
  line is too wide (`HarmEndScale`: the room the furthest harm takes past the barline shrinks with it; a step by the
  squeeze's ratio, as for two harms too close, shrank them too slowly to end inside within 154's passes), to two fifths
  of their size at most (the owner's choice for MuseNote, 2026-11-28).
- **What it changes.** On lines no break can shorten, harms set smaller, inside the line. The SVG only. No MEI, MIDI,
  timemap, pitch map or id.
- **Left as it was.** Lines the breaker counts as fitting: their harms judged against each other only, as before (a
  line squeezed for another cause, such as a harm timed at its measure's end, MuseNote's W203, is not treated here). A
  line whose harms cannot end inside even at two fifths is squeezed as before.

### 164. A line's last measure's overhang: the room made only as far as the line has room, and counted on every line (tb.70)

MuseNote plan V3_2_0_108 (root cause RC240, both its ways; findings W211, W192; and RC253, finding W228, found by the
plan's gates). Ours: upstream's develop has the same code (5109b20dd, 2026-11-25; aaf87149d, 2026-11-27).

- **The cause.** `AdjustXOverflowFunctor::VisitSystemEnd` widens a line's last measure so that its widest control event
  (dir, dynam, tempo) ends a unit before its right barline. (a) `CastOffSystemsFunctor` counted that room only for held
  measures taking a line alone (151), and there as the overhang past the measure's end (`GetDrawingOverflow`), short of
  the unit and the barline: the content's first measure (never held: the hold check runs only where the line holds a
  measure already) and a measure overhanging by 5 units or less (never held) took it uncounted, the line laid out wider
  than the page and squeezed (MuseNote's A Man Without Love, its first measure's "GUITAR" 1,565 units past the barline:
  in its editor's 900 tile the line 1,553 units too wide, its chord 639 past the end). (b) The room was made whatever
  the line had: a control event longer than the line widened the measure past the page, and the squeeze took the room
  back from the measure's notes, words and harms, while the event still ran past the line's end (MuseNote's Cinnamon
  Girl: lyrics typed as a direction of spaced-out text, 11,137 units past its barline, its measure's words drawn over
  each other even at two fifths of their size).
- **The fix.** (b) The room is made only as far as the line has room (`AdjustXOverflowFunctor::SetLineWidth`: the
  page's content width less the line's width, as `AlignMeasuresFunctor` sums it, run once before), where lines are
  broken to the page (breaks other than none, the page's width not adjusted): the rest of a longer event runs past the
  line's end, the measure keeping its spacing (the owner's choice for MuseNote, 2026-11-28). The one-line layout the
  breaker measures has no room: it widens no measure. (a) `Measure::GetDrawingOverflowRoom` is the room as the functor
  measures it (`AdjustXOverflowFunctor::CalcLastMeasureOverflow`, now shared with `VisitSystemEnd`), cached with the
  measure's width (`Measure::CacheXRel`: the cache has no positioners to measure). The breaker counts it beyond its
  harms' room (`CalcOverflowRoom`: the room 159 counts moves the barline first, and the two are shared): in the fit
  check, for the measure that would end the line; in 151's check that held measures and the next fit; and at every
  line's close (`CountOverflowRoom`: a break, held measures alone, the content's end; as far as the line has room),
  replacing 151's count. The content's last measure is never held (there is no next measure to hold it with): on tb.68
  the one-line layout's widening of it made its overhang none.
- **A tempo's box (RC253, W228).** `Page::LayOutHorizontally` draws the page, then `AdjustTempoFunctor` sets where a
  tempo's text starts from its start (`Tempo::m_drawingXRels`: over the meter, for a tempo on its measure's first beat
  with no start id), then `AdjustXOverflowFunctor` measures from the tempo's box. That box stayed where the drawing had
  put the text, at the offset the layout before had set (none on a load): the room counted for a line ending with
  such a measure was the layout's history's. Upstream's widening at a line's end reads it so; this patch's count on
  the one-line layout made a load and a relayout differ (MuseNote's gate of the reader's switch: 8 songs at its
  reader's 1000 drawn otherwise after paged, continuous, paged again; All By Myself's first line, one measure under
  "Slowly ♩ = 58", counted 731 units of room loaded, 138 after the switch). A harm's and an arpeg's positioners take
  their element's offset (`AdjustHarmGrpsSpacingFunctor`, `View::DrawArpeg`); a tempo's now does too: `DrawTempo`
  gives it the text's offset before drawing, so its box is measured from where the text starts, and
  `AdjustTempoFunctor` gives it the new offset, so the box moves with the text.
- **What it changes.** Where lines break and how a line's last measure is spaced in a score whose control events
  overhang their measures: a line ends a measure earlier where the room does not fit, and an event longer than the
  line's room no longer squeezes it. The SVG and the page count only. No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** Upstream's rule of 5 units for holding a measure. A break at a div, or at an encoded system break
  in smart mode, counts no room (152, 159, 160 count none there). With breaks none, or the page's width adjusted, the
  room is made as before.

### 163. A measure's alignments placed one at a time, for every staff in turn (tb.70)

MuseNote plan V3_2_0_108 (root cause RC223, finding W198). Ours: upstream's develop has the same code (5109b20dd,
2026-11-25).

- **The cause.** `AdjustXPosFunctor::VisitMeasure` placed a measure's alignments staff by staff: each staff's pass
  moved an alignment, and every one after it, by that staff's own shift, on top of where the staves before had put
  them. Where an earlier staff had moved a later alignment far enough already, a later staff's shift was added again:
  a meter changing on the lower staff alone at a line's start started the line's first measure 550 units past where
  the meter ends with its margin (two staves in five sharps); a lower staff's cautionary clef moved an upper staff's
  cautionary meter 89 units further from the barline; inside a measure, two staves each moving an alignment, the later
  inside the gap the earlier had widened, the measure took both shifts (48 units in a synthetic case).
- **The fix.** The measure's alignments are walked in order: each takes the shift the alignments before it made, once,
  and every staff in turn moves it as far as its elements there must go to clear what that staff drew before (each
  staff's state carried from its previous alignment: `AdjustXPosStaffState`, swapped in and out); so an alignment moves
  as far as the staff that needs most. A staff placed before at the same alignment has what it drew there moved with
  it (its minimum position, `m_minPosAlignment`). The shift is no longer applied in `VisitAlignment`. Both of the
  page's passes (the main one, and tablature's right barlines) take it. `CastOffSystemsFunctor::CalcScoreDefEnd` (152)
  counts a run of scoreDef alignments in that order.
- **What it changes.** A measure of several staves where one staff's shift was added on top of another's: narrower,
  as wide as the staff that needs most. A single staff is laid out exactly as before. The SVG and the page count only.
  No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** Upstream's rules for each staff's elements (nesting, dots and flags, ties, stem modifiers).

### 162. A staff's visibility read as an attribute that holds (tb.69)

MuseNote plan V3_2_0_107 (root cause RC243, findings W116 and W217). Ours: upstream's develop has the same code
(aaf87149d, 2026-11-27).

- **The cause.** `ReadMusicXmlMeasure` took each staff's visibility from the measure's own `<attributes>` only (by the
  staff's number since patch 105, upstream 8339461f8). A part's first `<attributes>` are renamed `mei-read` once
  `ReadMusicXmlPartAttributesAsStaffDef` has made the staff definitions from them, and those take a
  `<staff-details>`'s lines, size and tuning only: a staff hidden from the first measure was shown (W116). A measure
  with no `<attributes>` showed every staff, so a staff hidden from a later measure was shown again in the measure
  after (W217). MusicXML's attributes hold until they are changed; Finale and Sibelius hide an empty staff so. No song
  of MuseNote's catalog hides a staff.
- **The fix.** The reader keeps the staves a `<staff-details print-object="no">` hides (`m_hiddenStaves`, by `@n`),
  from every `<attributes>`, the first ones included, until a `<staff-details>` that does not hide them, and a measure
  with no `<staff-details>` for a staff hidden so writes it `@visible="false"`. A measure's own `<staff-details>` sets
  its visibility as before, and the first `<attributes>` count only where they hide a staff: a file that hides none
  keeps its MEI (9,702 of the catalog's 9,753 `<staff-details>` say `print-object="yes"`; the first measure's were
  never written).
- **Output change.** None for a file that hides no staff, which is every song of MuseNote's catalog: every output that
  differs from tb.68 is patch 161's.
- **Guards.** `test_tb69_reader_degrees_staves_engine.cpp` (MuseNote's corelib), RC243's six cases: a staff the first
  `<attributes>` hide is hidden from the first measure on; one hidden in measure 2 stays hidden in measure 3 and is
  shown again by measure 4's `print-object="yes"`; `<attributes>` with no `<staff-details>` keep it hidden; a
  `<staff-details>` with no `print-object` shows it; one with no number is every staff's (patch 105) and holds; a file
  that hides none writes what it wrote. Each of the three parts undone fails its case.

**Gate of tb.69** (patches 161 and 162, MuseNote plan V3_2_0_107, on tb.68). Native: the suite, 610 cases (100,389
assertions), and under ASan, integer-divide-by-zero and signed-integer-overflow 609 (100,372), no report; on tb.68 the
two new cases fail, 7 assertions, and each of the four parts undone fails its own. MuseNote's chord symbols, every one
of its 3,629 songs (168,740) read on tb.68 and tb.69: 283 in 73 songs differ, each only by the parenthesis of degrees
kept from printing, the ids the same. Parity against tb.68: 26,741 outputs, 292 differ, all of those 73 songs; seeded
ids 3,758 of 3,758; every input reads back from its MEI (4,152). The locator gate: 0 failures. MuseSync's 24 starters:
the same. The frozen readers' whole MEI: the same for the 3,629 songs (their export time aside). V3_2_0_92's taps of
the 73 songs (12 layouts, 3 renders each, 876 song-layouts): none right on tb.68 wrong on tb.69. MuseNote's export
gate in every format, run on tb.68 and tb.69 with the same export code: no song-aspect worse, its six refused exports
tb.68's (neume notation).

**Upstream status**: not offered.

### 161. A chord symbol's degree printed only where the file prints it (tb.69)

MuseNote plan V3_2_0_107 (root cause RC232, its engine half; finding W206). Ours: upstream's develop has the same code
(aaf87149d, 2026-11-27).

- **The cause.** `ConvertDegreeToText` writes every `<degree>` of a `<harmony>` in parentheses after the kind's text,
  and reads no `print-object`, MusicXML's way to keep a degree "from printing separately when it has already taken
  into account in the text attribute of the kind element". Dolet's files (for Sibelius and Finale) spell the kind
  "7sus" and keep its added 7 so: drawn B♭7sus(7). In MuseNote's catalog: 283 chord symbols in 73 songs.
- **The fix.** A degree with `print-object="no"` is skipped before the parenthesis opens; a chord whose degrees are
  all kept has none. A degree the file prints is printed as before, also where the kind's text spells it again
  (MuseScore 0.9 to 1.3's exports: 3,195 chord symbols in 765 songs, which MuseNote corrects in its files).
- **Output change.** The text of the chord symbols with a degree kept from printing, in the MEI (`<harm>`), the SVG
  and the exports: exactly 283 in 73 of MuseNote's songs, no other text (every song's harms compared, tb.68 against
  tb.69). Parity against tb.68: 292 of 26,741 outputs differ, all of those 73 songs (each song's MEI and its first
  page's SVG, and its MEI in the locator's two MusicXML corpora); no MIDI, timemap, pitch map or id.
- **Guards.** `test_tb69_reader_degrees_staves_engine.cpp`, RC232's four cases: B♭7sus with its 7 kept; of two degrees
  only the printed one in the parenthesis; a degree with no `print-object` printed; `print-object="yes"` printed. The
  `print-object` test undone fails the first two.

**Upstream status**: not offered.

### 160. Syllables laid out on their line as the line breaker counts them (tb.68)

MuseNote plan V3_2_0_103, amendment 2 (root cause RC239, finding W210). Ours: upstream's develop has the same code
(5109b20dd, 2026-11-25).

- **The cause.** Where a syllable would overlap the next, `AdjustSylSpacingFunctor` moves it back into the gap after the
  syllable before it (`Verse::AdjustPosition`, at most three drawing units), and makes what is left room in the
  measure (`MeasureAligner::AdjustProportionally`). (a) A line's first syllable never moves back: `VisitSystem` sets the
  free space to 0 at each line's start ("we never move the first one back"). `CastOffSystemsFunctor` fits measures by
  the widths of the one-line layout, where that syllable has the measures before it and moves back; on its line its
  measure takes the room instead, which the breaker counted nowhere. The line was laid out wider than the page and
  squeezed, its notes closer and its last chord past its end (MuseNote's Black Coffee in its 900 tile: "Love's" moved
  back 270 units on the one-line layout, its measure 247 wider on its line, the line 186 over the page). In MuseNote's
  catalog a third of the lines with words begin with such a syllable (17,609 of 51,854 at its reader's biggest notes,
  184 units on average). (b) A verse measures back, with no verse in the measures between, was compared with the
  previous across the width of the measure ended last only (each measure's end overwrote `m_previousMeasure`), as if
  the previous verse stood in it: overlaps that are none (2,737 in 958 of MuseNote's songs, on the one-line layout),
  the previous verse moved back for them and the next one's free space taken, and room made in the last measure from
  an alignment of another (296 places); a real overlap across a short measure was given none where the previous verse
  stands right of that measure's barline in its own, and the two were drawn over each other. On a line, the previous
  verse's measure also holds the line's clef and key: MuseNote's M-o-t-h-e-r, "gold," and "E" a measure apart, 1,152
  units clear on the one-line layout, 294 over each other on the line, the room put in the wordless measure between.
  `VisitSystemEnd` compared a line's last verse with the line's end so too, and moved it back for an overlap that is
  none.
- **The fix.** (b) Every measure ended since the previous verse, its own first, is kept (`m_previousMeasures`): the two
  are compared across the widths of them all, and the room for an overlap is made in the previous verse's own measure,
  from its alignment to that measure's right barline, as for neighbouring measures (as patch 156 does for harms);
  `VisitSystemEnd` compares the line's last verse with the line's end across the measures after it, and adds no room
  across measures, as before. (a) Upstream's rule stays; the breaker counts the room it takes. The functor, told the
  line of verses it is replayed (`SetLine`: a staff, its side, a verse number, as `RecordSylSpacingFunctor` keys them,
  patch 147), records in each measure how far each line of verses' first verse there moved back
  (`Measure::m_drawingSylMoveBacks`: an entry for each line of verses the measure holds; reset by
  `ResetHorizontalAlignmentFunctor`, cached by `Measure::CacheXRel`, which lays no verse out). `CastOffSystemsFunctor::
  CalcSylRoom` takes, for each line of verses, the first measure of the line holding it (with the measures held where
  they go with it, 151), and the line's room is the largest of their moves back: counted in the fit check, beside the
  harms' room (159); in the check that held measures and the next fit a new line (151); and in
  `System::m_castOffStartWidth` (153) where a line closes: at a break, for held measures taking a line alone, and at
  the content's end (a line's start comes on the last line too, unlike the harms' end). The content's first line
  counts none: its first verses moved back on the one-line layout neither.
- **What it changes.** Where lines break and how measures are spaced in a score with words: a line whose first
  syllables moved back on the one-line layout is counted with that room, and ends a measure earlier where it does not
  fit; wordless measures between syllables take no room for them, and a syllable over a whole short measure takes its
  room in its own. The SVG and the page count only. No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** A break at a div, or at an encoded system break in smart mode, counts no syllable room (152 and 159
  count none there). The one-line layout's room between a line's last syllable and the next line's first stays in the
  count: a line may be laid out narrower than counted, never wider. A line of one measure wider than the line, and the
  content's first measure's overhang counted nowhere, are MuseNote's W212 and RC240.

**Cases**: MuseNote's `test/native/test_tb68_chord_spacing_engine.cpp`, 10 for RC239 (synthetic scores). (b): a
syllable two measures after another, a wordless measure between, gives that measure no room, on the one-line layout and
on lines; on its line, a syllable a wordless measure after the line's first moves back as on the one-line layout; a
syllable over the whole short measure after it is given room in its own, the two clear; a line's last syllable with a
wordless measure after it stands against its note as on the one-line layout. (a): lines each opening with a syllable
that moves back on the one-line layout, at page widths 800 to 1,600 in tens, none laid out wider than it holds, and
justified, every word at its own size; two verses, verse 1 a word that moves nowhere and verse 2's first syllable
moving back, counted; measures as wide as their words (which no spacing estimate narrows) holding only those that fit
with the room, from 910; held measures (151) of such words opening a line, from 1,000; on pages so narrow (520 to 800)
that the estimate's slack is less than the room, the estimate leaving it; a score laid out again through the cache at
another width, broken as one loaded at it, none wider than it holds. (Each range starts where a measure with its line's
start fits a line alone; the held case holds no first measure, whose overhang RC240 counts nowhere.) On tb.68 before
the patch all 10 fail, and 156 to 159's 19 pass. Undone, each part fails its own: the widths of every measure
between (the first two of (b) and the line's end), the room in the previous verse's own measure (the short
measure's), the line end's comparison (its case), the record of the moves back (all six of (a)), the count in the
fit check (the measures as wide as their words), for the estimate at a break and at the content's end (the narrow
pages), for held measures (theirs), each line of verses' own (the two verses, and the two whose moving words are
verse 2's), the cache (its case); 156 to 159's 19 pass in each. (A first set of 8 cases passed with the fit
check's count, the estimate's or the held measures' undone alone: on lines not full, or whose measures the
estimate narrows, its slack takes a room of 270 units; the cases were made so each count is needed alone.)

**Gate of tb.68** (patches 156 to 160, MuseNote plan V3_2_0_103 and its amendments 1 and 2, on tb.67; the gate's fourth
run, the third on 156 to 159, the first two on 156 to 158). Native: the suite, 608 cases (100,309 assertions), and under
ASan, integer-divide-by-zero and signed-integer-overflow 607, no report; `tool/log_format_audit.py`: 301 engine sources,
0 calls. A Debug engine (signed overflow halting it) over every input: 3,612, all through, and through the frozen
readers the 3,392 MusicXML and ABC inputs, all through. Parity against tb.67: 26,741 outputs, 3,111 differ, all SVGs of
songs with chord symbols or words (3,075 and 36); no MEI, MIDI, timemap, pitch map or id; seeded ids 3,758 of 3,758;
every input reads back from its MEI (4,152). MuseNote's chord gate (every song with chord symbols, 2,988, and its 540
files corrected by plan V3_2_0_102; its 16 layouts and render paths), tb.67 to tb.68: two chords of a line drawn over
each other 282 in 39 songs to none (the 540: 82 in 12 to none); two different chords at one place over each other 2,442
in 587 to none; two under 100 units apart 175 in 62 to 6 in 5 (52 in 19 to 3 in 2), 84 to 96 units, in the 900 tile, on
lines whose chords are at two fifths already; chords drawn smaller 344 in 50 songs (132 in 16), at two fifths 15 in 5
(8 in 2); chords past their line's end 833 in 137 to 542 in 75 (145 in 43 to 76 in 20). Each of those was laid out
again and traced (310 distinct, the paged and continuous views drawing alike; the 540: 52): 202 in 29 songs are timed
at their bar's end and start at its barline (MuseNote W203; 25 in 7); 107 in 45 stand on a line of one measure that,
with its harms' room and the room its first syllables take, is wider than the line as counted, which no break can
shorten (MuseNote W212; 27 in 13); one, in the 900 tile, on the score's first measure, whose direction overhanging its
barline is never held, the line empty, nor counted (MuseNote RC240). (On the gate's third run, on 156 to 159, 36 more in
29 songs stood on lines whose first syllables were laid out wider than counted: patch 160's.) MuseNote's measure of
the syllables of its catalog (3,198 songs, its reader's biggest notes and its editor's 900 tile): verses compared
across measures with an overlap that is none, 2,737 on the one-line layout and 316 and 263 on lines, to none; lines'
first verses that moved back on the one-line layout, now counted, 19,142 of 52,380 lines and 26,076 of 71,124. The
reader switch over its 3,198 songs at its four page widths: none drawn otherwise on either engine; its loads draw
otherwise than tb.67's in 10,479 of 12,792 song-widths, in 2,803 songs, for their chords and words. The locator gate: 0
failures. MuseSync's 24 starters: the same. `bar_times.py`: as tb.67. MuseNote's export gate in every format, run on
tb.67 and tb.68 with the same export code: no song-aspect worse, its six refused exports tb.67's (neume notation). The
frozen readers' whole MEI: the same as tb.67's for the 3,629 songs, the 80 of 3.0.1 and the 194 ABC files. MuseNote's
lyric gate, every song with words (2,676) at its 16 layouts and render paths: no song draws more words over each other
at any layout (judged otherwise than on tb.67 in up to 699 songs, in the 900 tile, where lines now break otherwise); the
continuous view reached by a re-layout judged as a continuous load in every song. MuseNote's measure of every line of
its corpus (the reader's biggest notes and the editor's biggest zoom): 160,029 lines to 161,575; lines counted wider than
drawn by over 20 units 153 to 115, narrower 138 to 128, at the reader's biggest notes. V3_2_0_92's taps (213 songs, 12
layouts, 3 renders each, the third after the switch): none right on tb.67 wrong on tb.68, no bar misframed. Render time,
100 songs in two layouts, the two engines alternated, three passes each: +0.0 % (median; again alone on a machine at
load 14 to 24: +2.2 %), within the spread.

**Upstream status**: not offered.

### 159. The line breaker counts the room a line's last chord symbol takes at its end (tb.68)

MuseNote plan V3_2_0_103, amendment 1 (root cause RC231, finding W205). Ours: upstream's develop has the same code
(5109b20dd, 2026-11-25).

- **The cause.** `AdjustHarmGrpsSpacingFunctor::VisitSystemEnd` widens a line's last measure so that the line's last
  harm ends at its last barline (patch 156: also where the harm stands measures before the end).
  `CastOffSystemsFunctor` fits measures into a line by the widths of the score laid out on one line, where that harm
  reaches into the next measure with nothing to clear; it counted what a line draws beyond its measures (151, 152) but
  not this room. The line was laid out wider than the page, and `JustifyXFunctor`'s squeeze took the room back: the
  harm's start moved left with the notes, its width stayed, and it ended past the line's end (MuseNote's chord gate on
  tb.68 with 156 to 158: 788 harms in 132 songs, in its 16 layouts; a synthetic score at 900: 141 units).
- **The fix.** `Measure::GetDrawingHarmReach`: how far right of the measure's left its harms reach, each by its widest
  positioner, as `AdjustHarmGrpsSpacingFunctor` spaces them (a blank harm, one with no group or no aligned start: none);
  cached with the measure's width and overflow (`Measure::CacheXRel`), with the right barline's place
  (`m_cachedRightBarLineXRel`): the layout cache has no positioners to measure and restores no alignment (a relayout
  read the right barline where the last line's layout had left it). The breaker keeps how far each measure's harms
  reach on the one-line layout, and takes a line's from the measures it holds (`CalcHarmRight`: with the held
  measures where they go with it, 151, not where they go to the next line); `CalcHarmEndWidth` is the room past a
  measure's right barline. A measure fits its line only with that room, beside the cautionary change (152); a line
  counts it in `System::m_castOffStartWidth` (153) where it ends at a break and where a held measure takes it alone
  (151). The content's last line needs none: the one-line layout ends there too, and made the room in its widths.
- **What it changes.** Where lines break in a score with harms: a line whose last harm reaches past its last barline
  ends a measure earlier where the room does not fit, and the harm stays inside it. The SVG and the page count only.
  No MEI, MIDI, timemap, pitch map or id.
- **Left as it was.** A break at a div, or at an encoded system break in smart mode, counts no harm room (152 counts
  no start there either). The one-line layout's room between a line's last harm and the next line's first (156) stays
  in the count: a line may be laid out narrower than counted, never wider. A held line with both a direction and a harm
  past its barline counts both rooms, which the layout partly shares: narrower than counted, never wider. A harm timed
  at its measure's end starts at the right barline and stays past it (MuseNote W203).

**Cases**: MuseNote's `test/native/test_tb68_chord_spacing_engine.cpp`, 4 for RC231 (synthetic scores): bars whose
last chord reaches past their barline, at page widths 700 to 1,600 in tens, no line laid out wider than it holds and,
justified, no chord past its line's end; a chord on the last beat of every fourth whole-note bar, reaching over the
next bar and past it, counted where it stands; a bar held for a direction that overhangs it, with a chord past its
barline, the line before it broken as without the chord and its own line keeping the chord inside; a score laid out
again through the cache at another width (as MuseNote's editor zooms), its lines holding the bars a load's hold. On
tb.68 before the patch all 4 fail. Undone, each part fails its own: the room in the fit check (the first two), the
count for the estimate (the first two and the cache's), the held line's count and the held bars' reach kept apart
(the held bar's), the cached reach and the cached right barline (the cache's), a line's reach from all its bars (all
4); 156 to 158's 15 cases pass in each.

**Upstream status**: not offered.

### 158. A line too full for its chord symbols is laid out again, its notes tighter, then its chords smaller (tb.68)

MuseNote plan V3_2_0_103 (root cause RC211, finding W200; on patch 154). Ours: upstream's develop has the same code
(5109b20dd, 2026-11-25).

- **The cause.** `JustifyXFunctor` squeezes a line laid out wider than the page holds by one ratio, which takes back
  the room `AdjustHarmGrpsSpacingFunctor` gave its harms, two units between neighbours, as it took back its words'
  (RC211). Patch 154 lays such a line out again where its squeeze would draw a word over the next; it judged words only
  (`SafeSqueezeRatio`), and a squeeze drew harms nearer than they read apart, or over each other (MuseNote's Always
  And Forever, bar 32: two Em7/A an eighth apart, 25 units apart at the reader's biggest size).
- **The fix.** `SafeHarmSqueezeRatio` takes every two neighbouring harms of a line (a group on a staff, left to right;
  harms of one start move together, and a blank harm draws nothing): the lowest ratio that keeps each two
  `MIN_HARM_GAP` apart, 100 units, the gap under which MuseNote reads two chord symbols as one (the owner's choice,
  2026-11-27, over the whole two units). `Page::FitHorizontally` lays a line out again where its squeeze would go
  below that for its words or its harms: its notes tighter, then, where that no longer narrows it, its words or its
  harms smaller, each only where it is what cannot fit (`System::m_drawingHarmScale`, beside `m_drawingLyricScale`,
  drawn by `View::DrawHarm`), to two fifths at most (`MIN_LYRIC_SCALE`, the owner's choice for harms too). A line that
  cannot fit even then is squeezed as before.
- **What it changes.** The SVG of a line whose squeeze would have brought two harms under 100 units apart: its notes
  tighter, and where that is not enough its harms smaller. A line's words are judged as before. No MEI, MIDI,
  timemap, pitch map or id.

**Cases**: in the same file, 3 for RC211: a line too full for its chords is laid out with its notes tighter, the
chords whole; a squeeze that keeps the chords apart is left as before; chords that cannot fit their line whole are set
smaller on that line only, to two fifths at most. The first and the third fail on tb.67 and with 156 and 157; undone,
the chords' judging and their smaller drawing each fail both.

**Upstream status**: not offered.

### 157. Two different chord symbols at one place, the second drawn after the first (tb.68)

MuseNote plan V3_2_0_103 (root cause RC225, the engine's rule for the files the song tool never sees). Ours:
upstream's develop has the same code (5109b20dd, 2026-11-25).

- **The cause.** Files that give a chord changing during a note no time of its own write it as a second harmony before
  that note (Wikifonia's, through MuseScore 0.9 to 1.3; RC225), and `AdjustHarmGrpsSpacingFunctor` leaves harms of one
  place alone on purpose (its comment: when the first is aligned right, they need nothing). Both stand at the note:
  drawn over each other, the second unreadable (Picnic, bar 2: CMaj7 and Dm7). MuseNote corrected its catalog's files
  (plan V3_2_0_102); a file it opens from elsewhere still writes them so.
- **The fix.** A harm whose box meets that of a different harm already at its place, any of them, is drawn right of
  them all, two units (the room between neighbours) after the rightmost, and the harm after the place is spaced from
  it. The same harm
  written twice stays in one place, drawn as one: a repeated chord does not read as a change. Harms that do not meet
  (the first aligned right of its note, the second left) stay as they are. The move is the harm's own: `Harm` keeps a
  drawing X relative to its start (`m_drawingXRel`, as `Arpeg` does), reset by `ResetHorizontalAlignmentFunctor`,
  cached by `CacheHorizontalLayoutFunctor` (restored only where cached), given to each positioner it is drawn with
  (`View::DrawHarm`, which draws the harm at its start plus it).
- **What it changes.** The SVG of a score with two different harms at one place: the second drawn after the first,
  its measure widened for it. No MEI, MIDI, timemap, pitch map or id.

**Cases**: in the same file, 4 for RC225: two different chords at one note, the second drawn after the first; a
chord meeting an earlier chord of its place, not the last, drawn after them all; the same chord twice at one note
drawn in one place; chords at one note that do not meet left as they are. The first two fail on tb.67 and with 156
alone; undone, the move fails both, its check against every chord of the place the second.

**Upstream status**: not offered.

### 156. Chord symbols spaced in the order of time, from the widest at a place, and across measures with none (tb.68)

MuseNote plan V3_2_0_103 (root cause RC226, finding W200). Ours: upstream's develop has the same code (5109b20dd,
2026-11-25).

- **The cause.** `AdjustHarmGrpsSpacingFunctor` spaced each harm of a group from the one it visited before, in a
  measure's written order, and of harms at one place kept the one visited last. (a) Where a measure lists a harm before
  an earlier one, it was spaced from a harm to its right: the room `MeasureAligner::AdjustProportionally` made runs
  backwards (it moves only what stands after the later harm), and the two harms that are neighbours in time were never
  compared. MuseNote's Breathless, bar 55: a Bm7 its bar 54 (6/8) times past its end, which the MusicXML reader moves
  into bar 55 (patch 69, RC55), listed before bar 55's own Dm9 on its first eighth: Dm9 drawn 185 units over it. (b) The
  harm after a place was spaced from the last harm listed there, which can be narrower (One Night With You, bar 4:
  Fmaj7 and C at beat 4, the next bar's G7 spaced from C, Fmaj7 over it) or blank (Cambalache, bar 9: Fm, a sixteenth
  after F, spaced from a blank harm at F's note, a root written as nothing: 10 to 32 units over F at MuseNote's page
  widths 3000, 2100 and 1400). A blank harm at a place of its own took room too. (c) The first harm of a measure was
  compared with the harm before it by adding the width of the measure ended last. Where the harm before stands measures
  back, with no harm in the measures between, the widths of its own measure and of the others were missing, and the
  room went into the measure ended last, from an alignment of the other measure (`AdjustProportionally` moves what
  stands right of that alignment's X): none where the alignment stood right of that measure's end, the two drawn over
  each other (At Last, bars 16 to 18: G7#5b9 on bar 16's last beat, bar 17 a quarter with no harm, C69 on bar 18's
  first, 18 units over it at the reader's 3000, 48 with justification off), and more than needed, in the wrong
  measure, where it did not. `VisitSystemEnd` kept a line's last harm inside the line only where it stands in the
  line's last measure: from a measure before, it ran past the line's end.
- **The fix.** `VisitHarm` gathers each measure's harms of the group; `VisitMeasureEnd` sorts them by their start's
  alignment time (harms of one time keep their written order) and spaces each from the one before, as before. The harm
  after a place is spaced from the one there reaching furthest right; a place is an alignment, so a harm on a note and
  one timed at it share it. A blank harm, whose box has no width, takes no part: it is not spaced from and is given no
  room. Each measure ended since the harm before is kept, its own first (`m_previousMeasures`): the next harm, and the
  line's end, are compared with it across the widths of them all, and the room goes in its own measure, from its start
  to that measure's right barline, as for neighbouring measures.
- **What it changes.** The SVG where a measure's harms are not written in the order of time, where harms of one place
  are followed by a harm the last of them did not reach as far as the widest, where a blank harm stood between two, and
  where a harm's harm before stands measures back: the measures widen, or narrow, so that each harm clears the one
  before by two units, and the room for it goes in that harm's measure. A line whose last harm stands measures before
  its end is widened to end after it. No MEI, MIDI, timemap, pitch map or id.

**Cases**: in the same file, 8 for RC226: chords written out of time order spaced as chords written in order; a
chord the reader moves into the next bar, before that bar's own, spaced in time; the chord after a place spaced from
the widest of the place's chords, and from the widest where the last is drawn left of its note; a blank chord taking no
part; a chord whose chord before stands bars back, none between, spaced from it (At Last's shape: it clears by exactly
the two units); a chord that clears the chord bars before it given no room; a line's last chord, bars before the
line's end, kept inside the line. All 8 fail on tb.67. Undone, each part fails its own: the order of time (the two
of order), the widest of a place (the left-drawn one), the blank chord (its case), the measures ended since the chord
before (the two across bars), the room in the chord's own measure (the bars-back one), the line's end (its case).

**Upstream status**: not offered.

### 155. A score laid out again draws as it drew when loaded: no barline keeps a box from a layout before (tb.67)

MuseNote plan V3_2_0_101 (root cause RC224, finding W181). Ours: upstream's develop has the same code (5109b20dd,
2026-11-25).

- **The cause.** `Measure::SetDrawingBarLines` makes a repeat's end and the next bar's repeat start one barline within
  a line (`rptboth` on the first, none on the second's left) and two at a line break (the end closes the line, the
  start opens the next). `View::DrawMeasure` draws a barline only where it has a rendition, and drawing resets only the
  box of what it draws (`BBoxDeviceContext::StartGraphic`). A re-layout (`Toolkit::RedoLayout`: MuseNote's reader
  switches between paged and continuous by `setOptions` and `redoLayout`) first lays the whole score out on one line
  for the line breaker: there the repeat start the layout before had drawn at a line start is not drawn, keeps that
  box, and `AdjustXPosFunctor` makes room for it (383 units at Africa's bar 37). The line breaker and the spacing
  estimate read the widened bars: the pages broke and spaced otherwise than at the load. A load's first layout is not
  affected (nothing was drawn before it); every later one was.
- **The fix.** `ResetHorizontalAlignmentFunctor::VisitMeasure` resets the box of a measure's left barline at the start
  of each horizontal layout: a barline the layout draws gets its box as before, one it does not has none. A right
  barline always has a rendition (`SetDrawingBarLines` never leaves it none), so drawing resets its box every layout.
- **What it changes.** The SVG of a score laid out again after a layout that drew a repeat start at a line start which
  the one-line layout joins to the repeat end before it: it is drawn as a load. A load's output: none. No MEI, MIDI,
  timemap, pitch map or id.
- **Left as it was.** A layout makes its systems, and the clefs, keys and meters its lines start with, anew, with new
  ids: a re-layout's SVG carries other ids for those than the load's, as before.

**Cases**: MuseNote's `test/native/test_tb67_relayout_engine.cpp`: a score of bars each repeated, every line opening on
a repeat start split from the repeat end before it (at each of the reader's four page widths); laid out again with
nothing changed; switched from paged to continuous, against a continuous load; and back to paged, its MEI the load's
too: every page drawn as the load's, ids aside. On tb.66 the 12 re-layout checks fail (the last line 3 to 6 units wider
at the three widest pages; at the narrowest, one page becomes two); undone, the patch is tb.66.

**Gate of tb.67** (patch 155, MuseNote plan V3_2_0_101, on tb.66). Native: the suite, 579 cases (80,487 assertions),
and under ASan, integer-divide-by-zero and signed-integer-overflow 578, no report; `tool/log_format_audit.py`: 301
engine sources, 0 calls. A Debug engine (signed overflow halting it) over every input: 3,612, all through, and through
the frozen readers the 3,392 MusicXML and ABC inputs, all through. Parity against tb.66: 22,961 outputs, none differs;
seeded ids 3,218 of 3,218; every input reads back from its MEI (3,612). MuseNote's reader switch over its 3,198 songs at
its four page widths: after paged, continuous and paged again, tb.66 drew 128 song-widths in 76 songs otherwise than
the load, and the continuous view after the switch 129 otherwise than a continuous load; tb.67 none and none; its
loads, paged and continuous, the same as tb.66's (12,792 and 12,792). The locator gate: 0 failures. MuseSync's 24
starters: the same. `bar_times.py`: as tb.66. MuseNote's export gate in every format, run on tb.66 and tb.67 with the
same export code: no song-aspect worse, its six refused exports tb.66's (neume notation), and every file it writes the
same as tb.66's, its ids numbered in order (the gate loads unseeded). The frozen readers' whole
MEI: the same as tb.66's for the 3,089 songs, the 80 of 3.0.1 and the 194 ABC files. MuseNote's lyric gate, every song
with words (2,676) at its 16 layouts and render paths: each load judged as on tb.66; the continuous view reached by a
re-layout judged as a continuous load in every song (tb.66: 6 songs otherwise, up to 3 lines more). MuseNote's measure
of every line of its corpus (the reader's biggest notes and the editor's biggest zoom): every trace as tb.66's.
V3_2_0_92's taps (213 songs, 12 layouts, 3 renders each, the third after the switch): none right on tb.66 wrong on
tb.67, no bar misframed. Render time, 100 songs in two layouts, the two engines alternated, three passes each on a
loaded machine: within the spread (tb.67's median 4.5 % below tb.66's, its sum 1.5 % below; one pass after the other
had read +10.9 %, the load's drift).

**Upstream status**: not offered.

### 154. A line too full for its words is laid out again: its notes tighter, then its words smaller (tb.66)

MuseNote plan V3_2_0_98 (root cause RC211, finding W187; what remains: MuseNote W192). Ours: upstream's develop squeezes
the same way (2026-11-24).

- **The cause.** `JustifyXFunctor` fits a system laid out wider than its page by one ratio below 1 over its justifiable
  width. The words are spaced to touch (`AdjustSylSpacingFunctor`, `lyricWordSpace`): squeezed, they are drawn over
  each other. In MuseNote's 2,676 songs with words, on tb.65: 4,442 places (on 1,553 lines of 368 songs) in its editor
  at its biggest zoom (900 wide), 305 (75 lines, 39 songs) in its reader at its biggest notes (1000); with
  justification off, none. Three quarters stand on a bar wider than its line alone; the rest on lines the breaker
  overfilled (151 to 153).
- **The fit** (`Page::FitHorizontally`, between `LayOutHorizontally` and `JustifyHorizontally`, where justification
  applies: breaks, no `noJustification`, no `adjustPageWidth`). A system whose justification ratio
  (`System::GetJustificationRatio`, as `JustifyXFunctor` computes it) is below 1 and below the lowest that keeps each
  word clear of the next and each hyphen its dash (`SafeSqueezeRatio`, by the distance between their notes, which the
  squeeze moves) is laid out again:
  - first with its notes tighter: `System::m_drawingSpacingFactor`, times the ratio, while that narrows the system by
    a hundredth at least (`EstimateJustificationRatio` returns its estimate times the factor, past its bound);
  - then with its words smaller: `System::m_drawingLyricScale`, times the ratio, while the squeeze would still draw a
    word over the next, down to two fifths (MuseNote's floor): smaller words open the gaps between them whether or not
    the system narrows. The syllables' text only (`Syl::GetDrawingLyricScale`, in `View::DrawSyl`; an elision's mark
    with it); word gaps, hyphens and their lines keep the option's size;
  - at most 8 passes over the page; a system with no words, or with its words at two fifths, is squeezed as before.
    `Page::LayOut` sets both back to 1 first.
- **What it changes.** The SVG of a line squeezed so that its words were drawn over each other: its notes, and on some
  its words smaller. A squeeze that keeps the words clear, and a line without words, are as before. No MEI, MIDI,
  timemap, pitch map or id.
- **Left as it was.** A line whose words cannot fit even at two fifths is squeezed, its words at two fifths
  (MuseNote W192).

**Cases**: `test/native/test_tb66_line_fit_engine.cpp`: a line too full for its words is laid out with its notes
tighter, the words whole; a squeeze that keeps the words apart is left as before (it holds on tb.65 too, as it must);
words that cannot fit their line whole are set smaller on that line only, to two fifths at most. The other two fail on
tb.65. Undone, each part fails its own: `FitHorizontally`, the notes stage, the words stage, the safe squeeze, the
floor, the smaller words drawn. One part has no case of its own: the squeeze measured by the notes' distance, not the
syllables' (a syllable pulled into the room before it, in a narrow window no synthetic input reached); MuseNote's
lyric gate guards it (All in Love is Fair).

**Gate of tb.66** (patches 151 to 154, MuseNote plan V3_2_0_98, on tb.65; the gate's fourth run, on 152's third
form). Native: the suite, 575 cases (80,321 assertions), and under ASan, integer-divide-by-zero and
signed-integer-overflow 574, no report; `tool/log_format_audit.py`: 301 engine sources, 0 calls. A Debug engine
(signed overflow halting it) over every input: 3,612, all through, and through the frozen readers the 3,392 MusicXML
and ABC inputs, all through. Parity against tb.65: 22,961 outputs, 3,226 differ, all SVG, as declared (lines break and
space otherwise); no MEI, MIDI, timemap, pitch map or id; seeded ids 3,218 of 3,218; every input reads back from its MEI
(3,612). The locator gate: 0 failures. MuseSync's 24 starters: the same. `bar_times.py`: as tb.65. MuseNote's export
gate in every format: no song-aspect worse, its six refused exports tb.65's (neume notation). The frozen readers' whole
MEI: the same as tb.65's for the 3,089 songs, the 80 of 3.0.1 and the 194 ABC files. MuseNote's lyric gate, every song
with words (2,676) at its 16 layouts and render paths, each syllable judged against its own size on tb.65: words over
each other on one bar alone, Cinnamon Girl's, its words at two fifths (MuseNote W192): 2 places at the reader's biggest
notes (tb.65: 305, in 39 songs), 3 in the editor's biggest zoom (tb.65: 4,442, in 368); none on a line whose words
are not at two fifths, and no word below two fifths; lines with smaller words: 175 at the reader's biggest notes, 1,545
in the editor's biggest zoom (75 at two fifths), 3 at its 1,400 and 1 in A4 print. Lines, each counted as it is drawn:
more than on tb.65, the more the narrower the page (the reader's biggest notes 54,925 to 62,901, +14.5 %; the editor's
biggest zoom +15.0 %; A4 print +5.5 %; the editor's 3,600 tile +1.7 %). MuseNote's measure of every line of its corpus
(3,198 songs at the reader's biggest notes and the editor's biggest zoom, 160,029 lines): every line's start counted
exactly as it is drawn but 170, those declared under 152 (a barline split at the break, 168 lines; an arpeggio on the
first chord, 2). V3_2_0_92's taps (213 songs, 12 layouts, 3 renders each): none right on tb.65 wrong on tb.66, no bar
misframed. Render time, 100 songs in two layouts: +9.2 % to +9.7 % (four runs). The gate's third run, on 152's second
form, had passed every gate, with 568 lines' starts a unit off; 11 SVGs differ between the two.

**One commit** (c8fe8fa): 151 to 154 are one commit, not one each as the patch queue's rule says (MuseNote's
`corelib/verovio/AGENTS.md`): each builds on the one before in the same functions, and they were never built apart.
Kept so by the owner's decision of 2026-11-25; the tag is not moved.

**Upstream status**: not offered.

### 153. The spacing estimate counts what the line breaker counted beyond the measures (tb.66)

MuseNote plan V3_2_0_98 (root cause RC215, finding W187). Ours: upstream's develop is the same (2026-11-24).

- **The cause.** `System::EstimateJustificationRatio` stretches a line's notes before it is laid out, by the room its
  measures' cast-off widths leave on the page. Those widths are stored before the line has a drawing scoreDef: its
  staff labels counted nothing, and a later line's clefs, key and meter nothing. A line that fitted at the break grew
  when it was laid out, and was squeezed (with 152's cause, a fifth of the overlaps of MuseNote's editor at its
  biggest zoom, in its trace on tb.64).
- **The fix.** `System::m_castOffStartWidth`: what the line breaker counted for the line beyond its measures (the first
  line's labels; a later line's start, 152; the cautionary change a line ends with, 152; a held line's overhang, 151).
  The estimate counts it with the margins.
- **What it changes.** The note spacing of a line the estimate stretched into room it did not have: any score's lines
  may space otherwise. The SVG only.

**Cases**: `test/native/test_tb66_line_fit_engine.cpp` in MuseNote's `corelib/verovio` (8 cases for patches 151 to
154): with the staff labels shown, a line whose bars fit is laid out no wider than its width. It fails on tb.65, and
with the stored width undone (as RC214's and RC216's do, which count through it).

**Upstream status**: not offered.

### 152. The line breaker counts the start a new line draws, and the change a line ends with (tb.66)

MuseNote plan V3_2_0_98 (root cause RC216, finding W187). Ours: upstream's develop is the same (2026-11-24), its
comment saying what was missing ("we would need two parameters").

- **The cause.** `CastOffSystemsFunctor` counted a line's start as the last scoreDef's own drawing width
  (`ScoreDef::GetDrawingWidth`, from `View::SetScoreDefDrawingWidth`: a G clef and 0.4 of a sharp for any key, no
  meter), and as 0 until it met one; after a change mid-score, that change's own width. A key of many accidentals, a
  meter at a line's start and a change's real state were not counted. Nor was what a line ending before a change of
  clef, key or meter ends with: that change, cautionary (`SetCautionaryScoreDefFunctor`).
- **The fix.** The scoreDef a later line starts with (`m_upcomingScoreDef`) is kept apart from the current line's
  start: the page's drawing scoreDef, each change applied as it is met (its draw flags, as the engine sets them, are
  the change the next measure draws), and each clef or key inside a measure as `ScoreDefSetCurrentFunctor` applies
  them, the flags cleared after each measure (`ApplyMeasure`). What each staff draws is taken as the engine draws it
  and `BBoxDeviceContext` bounds it (`CalcClefExtent`, `CalcKeyExtent`, `CalcMeterExtent`, `AddGlyphsExtent`): a clef
  by its glyph (a tablature's at its notation size); a key's accidentals stepped by their advance (as a device context
  measures it, rounded up: `CalcGlyphAdvance`) and a step, and its naturals, where `View::DrawKeySig` draws them, by
  their width and a step of their own; a meter's lines of figures, its summands joined by their sign, each centred on
  the advance of the line with the more glyphs, and its enclosing glyphs; each with its margins, and an element drawn
  empty (a key of none, a hidden clef) with none. And it is placed as `AdjustXPosFunctor::VisitMeasure` places a
  measure's scoreDef alignments (`CalcScoreDefEnd`): staff by staff, each element moving its alignment, and every one
  after it, as far as it must to clear what its staff drew before. So a key goes clear of the widest clef of the
  staves that draw a key, and a staff with a key of none draws its clef alone; a staff placed after another moves on
  alignments the first placed already, and every one after them: a meter changing on the lower staff alone moves the
  line's first bar on by the upper staff's key as well (about 550 units in the case below). What each staff draws is
  what the engine's draw flags say, kept as the engine keeps them: a key changing on any staff is drawn again on every
  staff (`ReplaceDrawingValuesInStaffDefFunctor`), empty where it is a key of none.
  - A new line's start (`CalcLineStartWidth`) is where its first measure's left barline goes after its clefs and keys
    and a meter changing there, less where it went within the line: a change right before that measure was laid out
    there, its naturals with it. The room a line's first measure keeps clear of a system start line, on a system of
    several staves or with a group symbol (`AdjustXPosFunctor`, a barline's width). And the abbreviated labels.
  - A measure fits its line if it fits with the changes between it and the next measure, which a line ending there
    ends with, cautionary (`CalcCautionaryWidth`, `CalcChangeWidth`: placed so from the measure's right barline; an
    ending's end or another milestone may stand among them).
  - A line starting with a held measure (151) takes its start and the line before it its end from that measure.
  - The first line's start stays in its first measure, whose width holds it.
- **For the counting** (found by MuseNote's measure of every line of its corpus, below):
  - `Clef::GetClefGlyph` and `MeterSig::GetSymbolGlyph` take the resources to look the glyph up in (`clef.h/.cpp`,
    `metersig.h/.cpp`; the calls before hand theirs on, unchanged). The clef and meter counted are a staffDef's
    current ones in the breaker's copy of a scoreDef, in no document: `Object::GetDocResources` finds none for them
    (and warns), the clef's glyph came back 0, and the meter's lookup by glyph name or number would have used the
    missing resources.
  - `View::DrawLabels` stores the abbreviated labels' width, which the breaker counts for every line but the first,
    before it draws the full label or finds it empty (`view_page.cpp`): a part whose name is hidden, its abbreviation
    drawn on the next lines, kept none. Only the breaker reads that width.
- **What it changes.** Where lines break: in a key of any accidentals, after a change, before one, in a system of
  several staves, with a hidden name's abbreviation. Any score's lines may break otherwise; in a key of several
  accidentals they hold fewer bars, which tb.65 set past their width and squeezed. The SVG and the page count only.
- **Left as it was.**
  - An encoded system break taken in `smart` mode starts a line whose start is not counted, as before (neither MuseNote
    nor MuseSync breaks in that mode).
  - A barline the engine draws otherwise at a break than within a line (`Measure::SetDrawingBarLines`: a repeat end
    and the repeat start after it, or a double barline on either side, are one within a line and split at a break) is
    counted as the one-line layout has it: the line starting there is 104 to 135 units short (168 lines of MuseNote's
    corpus: 74 at its reader's biggest notes, 94 in its editor at the biggest zoom).
  - An arpeggio on a line's first chord is spaced against the line's start (`AdjustArpegFunctor`, which moves the
    first measure's left barline with it), in the one-line layout against the bar before: the line is 29 units short
    (Ashoken Farewell's bar 18, at both).
  - A held line's overhang is the one-line layout's; the final layout may widen the line by more.
  - Not counted, as on tb.65: a clef's enclosure (`@enclose`), a mensur, a meter of several (`meterSigGrp`), a key's
    own accidentals (`keyAccid`: counted as its type's), and a clef or meter in a font of its own (`@fontname`).

**Cases**: in the same file: a key of seven flats, a change of key and of meter mid-score: no line is laid out wider
than its width; in bars of quarters, at every page width from 700 to 1,600 in tens, a line of two bars or more starting
right after a key change holds the bars the next line holds, which starts alike, and one ending before a key change
that cancels the old key (MusicXML `<cancel>`) is laid out no wider than its width. Each fails on tb.65. And the guard
the plan named (`test/native/test_tb66_line_counts_engine.cpp`): through a subclass of the toolkit, on every line of
nine scores at page widths 700 to 1,600 (the two-staff ones in tens), what the breaker counted
(`System::m_castOffStartWidth`) against what the line draws beyond its measures (its labels, its first measure's left
barline moved, its last measure's end grown past its right barline, from the score laid out on one line): seven flats;
changes of key and meter, a key cancelled and one of none; a hidden name's abbreviation; and two staves, each score a
placement a wrong rule misses: the wider clef on one and the wider key on the other; a bass in C beside a clarinet in
seven sharps; a meter changing on the lower staff alone, at a line's start; and at a line's end, the key changing on
the upper staff and the clef on the lower, the meter on the upper and the key on the lower, and the meter (16/16) on
the upper and the clef on the lower with no key changing, those of a change checking that a line starts at its bar.
Two of the line's ends are MEI: MusicXML puts a clef change inside its bar, and a staff's meter changing with its key.
It reads a member 153 adds and does not build on tb.65; it failed on tb.66 as first built (the gate's second run), and
on 152's second form, which took each alignment as its widest staff's (the bass in C: every later line 34 units
over). Undone, each part fails its own: the line's start, the cautionary change, the change at a line's start taken
off, the naturals, the start line's room, the clef's resources, the abbreviation's width, a glyph's right by its box
(not its advance), the advances rounded up; and the placement: each alignment by its widest staff (the bass in C, 34
units a line), each staff's own start (the two of keys, 36), alignment by alignment with no shift carried (the meter
on the lower staff, 550), and the right barline's end before a cautionary change (the meter and the clef, 13). A held
line's own start has no case of its own: MuseNote's measure of every line of its corpus guards it (the gate of tb.66,
under 154).

**Upstream status**: not offered.

### 151. A measure held for what overhangs it takes a line alone when it does not fit with the next (tb.66)

MuseNote plan V3_2_0_98 (root cause RC214, finding W187). Ours: upstream's develop is the same (2026-11-24).

- **The cause.** `CastOffSystemsFunctor::VisitMeasure` holds a measure whose content overhangs its barline by more than
  5 units (a direction, a dynamic, a tempo), so that no break comes between it and the next. At the break the held
  measures and the next went to the new line together, unchecked: two measures that do not fit one line were set on
  one, and squeezed (a quarter of the overlaps of MuseNote's reader at its biggest notes, in its trace on tb.64).
- **The fix.** At a break the held measures and the next must fit the new line together, with what that line ends
  with (152). If they do not, the held measures take that line alone, and the next begins the line after. A line that
  ends with a held measure counts what overhangs it, which the layout makes room for (`AdjustXOverflowFunctor`), and a
  change right after it, cautionary (152), so the estimate leaves room for them (153).
- **What it changes.** Where lines break after a held measure. The SVG and the page count only.

**Cases**: in the same file: a measure held for a direction's words that overhang its barline, which does not fit with
the next, takes a line alone, and no line is laid out wider than its width. It fails on tb.65, with the held measures
alone undone, and with the held line's overhang undone.

**Upstream status**: not offered.

### 150. Each part's key and meter change is its own (tb.65)

MuseNote plan V3_2_0_97 (root cause RC127, finding W120). Ours (upstream #3877: "no plans").

- **The cause.** `MusicXmlInput::ReadMusicXmlAttributes` read a key or meter change after the first bar from the first
  part only, into a score-wide `scoreDef` every staff took: another part's own change was dropped (only its meter's
  unit kept), and one numbered for one staff of a part (`<key number="2">`) was every staff's. A part's staff showed
  the first part's key, as a B-flat instrument after a key change, and its notes were spelt by it (a D sharp in four
  sharps written with a sharp, the key drawn being two). Their sound was right (patch 18 reads each note's `<alter>`).
  The first bar was right already: each part's key is its own `staffDef`'s.
- **Each part's change is recorded** for the staves it is for, as it is read (`RecordStaffChanges`: a key or meter
  with a number its staff's alone; the first of a bar, as before), and **written once every part is read**
  (`ResolveStaffChanges`, before the clef changes are placed). A change every staff has, alike, stays score-wide, as the
  first part's was read: no object is made, so every id is as before. Any other goes to a `staffDef` of each staff it
  is for, in the bar's `scoreDef` (the engine draws a staff's own: `ScoreDef::ReplaceDrawingValues(const StaffDef *)`;
  the reader's pass for the notes' signs reads it there): the first part's object is moved to the first of its staves it
  was read for (a copy to the others), so a staff that does not change keeps its key or meter; a later part's is made
  then (`ConvertKey`, `ReadMusicXMLMeterSig`, the reader's state they set restored).
- **What it changes.** A score whose parts change key or meter differently, or alone, or for one staff: its MEI, SVG and
  the notes' written signs; new objects, so new ids, in such a score only. No song of the corpus has one (345 of 3,198
  change key or meter after the first bar; the one with several parts changes alike), so none changes.
- **Left as it was.** A part's first-bar `<staff-details print-object="no">` (MuseNote W116). MuseNote's notation model
  holds one meter for every staff, so a part's own meter is taken there for every part (MuseNote W189, RC213).

**Cases**: `test/native/test_tb65_key_meter_per_part_engine.cpp` in MuseNote's `corelib/verovio`, 7 cases: a later
part's key change alone is its staff's (the MEI, the key drawn, its D sharp unwritten); the first part's alone; two
parts changing differently (a B-flat instrument); parts changing alike stay score-wide; a key numbered for one staff of a
two-staff part; a later part's meter alone; a single part's key and meter score-wide. On tb.64 the five of a staff's own
fail; the alike and single-part cases hold, as they must. Each part undone fails its own: nothing recorded, or nothing
written (the five of a staff's own fail); every change taken as not alike (the alike and single-part cases); a key's
number not read (the numbered one); the first part's object left score-wide (the three where its change is not every
staff's).

**Gate of tb.65** (patches 148 to 150, MuseNote plans V3_2_0_95 to V3_2_0_97, one gate, on tb.64). Native: the suite,
566 cases (19,144 assertions), and under ASan, integer-divide-by-zero, signed-integer-overflow and libc++'s checks 565,
no report; `tool/log_format_audit.py`: 301 engine sources, 0 calls. A Debug engine (asserts on, signed overflow halting
it) over every input: 3,612, all through, and through the frozen readers the 3,392 MusicXML and ABC inputs, all through,
no report. Parity against tb.64, drawn with tb.65's engine data: 22,961 outputs, 1 differs, as declared: Honky-Tonk
Woman's SVG (its 8 triangle heads, their stems and boxes, two beams with them); seeded ids 3,218 of 3,218; every input
reads back from its MEI (3,612). The locator gate: 0 failures. MuseSync's 24 starters: the same. `bar_times.py`: as
tb.64. MuseNote's export gate in every format: no song-aspect worse. The frozen readers' whole MEI: the same as tb.64's
for the 3,089 songs, the 80 of 3.0.1 and the 194 ABC files. The gate's first run drew with the apps' data, which has no
triangle until tb.65 is vendored, and showed no difference; its overflow check found `View::DrawText`'s, fixed before
the tag (149); the steps that read no drawing stand from it.

**Upstream status**: not offered.

### 149. No arithmetic on unset values, and nested tuplets' ratio as a fraction (tb.65)

MuseNote plan V3_2_0_96 (root causes RC209 and RC210, findings W154 and W188). Ours.

- **Unset values (RC209).** The engine did arithmetic on an unset place or box edge before testing for unset, a signed
  overflow the language leaves undefined (the release build wrapped it, and the wrapped value happened to change
  nothing drawn). Each is tested first now:
  - `Rest::GetOptimalLayerLocation` added the rest's offset to the other layers' place, unset when none of their
    elements beside it gives one (their rest, a space): that place is no candidate, as the current layer's unset place
    already was none;
  - `BoundingBox::HorizontalLeftOverlap` and its three siblings read the edges of an element with no box of its own
    (a whole-bar rest of a pickup, when the layers are adjusted: `Stem::CompareToElementPosition`): no box, no overlap,
    as `VerticalSelfOverlap` has it;
  - `Slur::AddSpannedElements` read a chord's edges, which has no box of its own (its notes, stem and dots are spanned
    with theirs): such an element lies under no part of the slur; a tuplet bracket and a cross staff still read;
  - `View::DrawText` read the right of a text that drew nothing (an empty syllable: the frozen 6.2.0 reader's, of an
    empty `<text>` after an elision): the drawn right stays where the last text drawn put it. Found by the gate's new
    check.
- **The ratio of nested tuplets (RC210).** `LayerElement::GetAlignmentDuration` multiplied the levels' ratios (our patch
  of the levels) in an int: a MusicXML tuplet of 70000 in 40000 over a time-modification of 3 in 40000, the reader
  nesting a hidden 3 in 70000 inside it, passed it, and its notes were timed backwards. The product is a `Fraction`,
  reduced as it is taken and fitted to an int (`Fraction::Fit`); the duration takes only the ratio, so every ratio that
  fitted times the same.
- **The gate's class guard.** The native suite's sanitizer build and the Debug engine over every input check signed
  overflow too, failing on any report.
- **What it changes.** Nothing drawn or played that fitted before: the overflows' wrapped values were never chosen. The
  tuplet's timing in a file of numbers past an int.

**Cases**: `test/native/test_tb65_unset_values_engine.cpp`, 5 cases: two layers resting together; a stem beside a
pickup's whole-bar rest; a slur over a chord; an empty syllable's text (A Big Hunk O' Love, read through the frozen
reader as the app imports a score); a note in tuplets whose ratios multiply past an int (timed by the product; a product past an int even reduced keeps its notes in
order). On tb.64 each halts at its overflow (built with
the check), and the tuplet's timing fails in any build. Each test undone halts its own case under the check: the
rest's, the overlap readers', the slur's, the text's (the song), the tuplets' product.

**Upstream status**: not offered.

### 148. Triangle noteheads are drawn as triangles (tb.65)

MuseNote plan V3_2_0_95 (root cause RC157, finding W141; with it MuseNote's own: the app's staged data, RC207/W185,
and each app's data, RC208/W186). Ours: upstream keeps the triangles unsupported (develop, 2026-11-22), Leipzig having
none.

- **The cause.** `Note::GetNoteheadGlyph` had its triangle cases commented out, and the fonts' data held no triangle
  (`fonts/supported.xml` left them out): a note with `head.shape="isotriangle"` (MusicXML `<notehead>triangle`) was a
  plain head.
- **The cases.** An up triangle by its duration and fill, as the diamond and the rectangle are: breve and longer E0BA,
  whole E0BB, half E0BC (solid E0BE), quarter and shorter E0BE (void E0BD); a right triangle (`rtriangle`) E0C8 white,
  E0C9 black, by the diamond's rule. Drawn where the font has the glyph (`Resources::GetGlyph`); a font without it
  gives the plain head.
- **The glyphs, optional.** `fonts/supported.xml` takes the up triangles (E0BA–E0BE) and the right ones (E0C8, E0C9),
  marked `optional="yes"`: the engine requires its default fonts (Bravura, Leipzig) to hold every glyph it supports, and
  Leipzig has no triangle ("Expected 657 default SMuFL glyphs but could load only 650", then "Leipzig font could not be
  loaded", at every start). `fonts/generate.py` counts `SMUFL_COUNT` over the required glyphs (650) and writes
  `IsOptionalSmufl`; `Resources::LoadFont`'s check of a default font, by that count, is unchanged. The data: Bravura and Petaluma
  all seven, Gootville the up ones, Leland E0BD and E0BE, with their anchors (the stems at the base's corners).
- **What it changes.** A triangle note's head and its stem: Honky-Tonk Woman's 8 in the corpus: its SVG alone, in parity against tb.64 (the gate of tb.65, under
  150).

**Cases**: `test/native/test_tb65_triangle_noteheads_engine.cpp`, 6 cases: each duration and fill of both triangles
in Bravura; a MusicXML triangle read and drawn; a triangle's stem at its base, where the glyph's anchors put it; with
Leipzig, the plain head; a plain note and a diamond as before; the default fonts load with no error. On tb.64 the three
of the triangles fail; the others hold, as they must. Each part undone fails its own case: the up triangles (their
three), the right ones, the plain head where the font has no triangle (Leipzig), the glyphs' anchors (the stem), and
`SMUFL_COUNT` over every supported glyph, 657 (Leipzig incomplete: the default fonts' case).

**Upstream status**: not offered.

### 147. The lyrics of two voices on one line, and lyrics placed above (tb.64)

MuseNote plan V3_2_0_94 (root causes RC205 and RC206, findings W183 and W184). Ours, on the idea of upstream's
e5f1b2456 (#4493, 6.4.0), whose code stands on 6.3.0's lyric elements (#4405, not taken: 22 hunks on 6.2.0), with its
reader line.

- **Two voices, one line (RC205).** The engine draws every voice's verse of one number on one line (`View::GetSylYRel`
  goes by the verse number), but `Page::AdjustSylSpacingByVerse` spaced each voice's words alone (patch 85's
  `RecordSylSpacingFunctor`, by staff, layer and verse), so one voice's word ran into the other voice's next. A line of
  verses is now a staff's side and verse number, every voice of the staff together: `RecordSylSpacingFunctor` records
  and replays it, and `AdjustSylSpacingFunctor` spaces a measure's verses at its end, in the order of their alignments
  (`AdjustVerse`, the body `VisitVerse` had). Two verses of different voices at one alignment are not spaced against
  each other: the one reaching furthest right is the previous, and the others move with it (spaced, they asked the
  measure for room from their alignment to itself, which widened it and left them as they were). Each voice keeps its
  own label abbreviation, shown on its first verse of a system.
- **Placed above (RC206).** The MusicXML reader left a lyric's `placement` unread (6.2.0's line was commented out); it
  is read into `verse@place` (upstream's line), which the engine already draws above the staff. The frozen 6.2.0
  reader is not touched.
- Left out of #4493: one line shared by a staff's lyrics below and the next staff's above (`ShareLyricLines`). No song
  of MuseNote's has lyrics on two staves of a part, and such lyrics keep their own room, as before.
- **What it changes.** A staff with one verse number in two voices, and a verse marked above: in MuseNote's songs the
  SVG of 16 (15 with two voices' lyrics, and Paperback Writer's verse 5 above the staff) and Paperback Writer's MEI
  (`verse@place`). No MIDI, timemap, pitch map or id. A staff with one voice's lyrics is spaced as before, in the same
  order.

**Cases**: `test/native/test_tb64_lyric_lines_engine.cpp` in MuseNote's `corelib/verovio`, 5 cases: two voices' words
word after word drawn apart, and in the order sung whichever voice the page draws first; two voices' words at one time
keep their note's place and the measure its width; a lyric placed above is read so and drawn above the staff, one with
no placement below, as before; each voice's label abbreviation on its first verse of a system. On tb.63 3 of the 5
fail; the cases of one time and of the labels hold, as they must. Each part undone fails its own case: the line keyed by
voice again, no order at the measure's end, no rule for one alignment, no reader line, the labels shared.

**Gate of tb.64** (patch 147, MuseNote plan V3_2_0_94, on tb.63). Native: the suite, 548 cases (18,832 assertions), and
under ASan, integer-divide-by-zero and libc++'s checks 547, no finding; `tool/log_format_audit.py`: 301 engine sources,
0 calls. A Debug engine (asserts on) over every input: 3,612, all through, and through the frozen readers the 3,392
MusicXML and ABC inputs, all through. Parity against tb.63: 22,961 outputs, 19 differ, as declared: the 16 songs' SVG
and Paperback Writer's MEI (read, seeded, read back); seeded ids 3,218 of 3,218; every input reads back from its MEI
(3,612). The locator gate: 0 failures. MuseSync's 24 starters: the same. `bar_times.py`: no song breaks a rule.
MuseNote's export gate in every format: MusicXML and ABC as before; the Humdrum export cannot hold the new
`verse@place` (Paperback Writer), Humdrum keeping no side for a lyric (MuseNote RC212, accepted by its owner
2026-11-23). The
frozen readers' whole MEI: the same as tb.63's for the 3,089 songs, the 80 of 3.0.1 and the 194 ABC files. On
MuseNote's 12 layouts and 3 ways of drawing a page, over its 2,676 songs with words: no syllable of one voice over
another's but in the editor's narrowest tile, where 4 places of 13 remain, an older fault of the narrowest sizes
(MuseNote W187, RC211). MuseNote's taps (its V3_2_0_92 probe, 116 songs): none right on tb.63 is wrong on tb.64.

**Upstream status**: not offered.

### 146. Every copy the order of play makes has its own id (tb.63)

MuseNote plan V3_2_0_93 (root cause RC204, finding W85). Ours. Where an MEI order names a part again from inside an
order being played, `ExpansionMap::Expand` makes a new container for that pass, a section, ending, `lem` or `rdg` as
the part's own is. It named it by `GeneratePredictableIDs`, `<id>-rend<N>` with N one past the copies of `<id>` the
expansion map records, and never recorded it there, as it records each copy of a part
(`AddExpandedIDToExpansionMap`). Every new container of a part so took the same name: an order four levels deep made
30 sections `R-rend2`, ten levels deep 2,046; and none led back to the container as written
(`GetNotatedIdForElement`, `GetExpansionIdsForElement`).

- **Each new container is recorded** as a copy of the container it repeats, as each copy of a part is: the next one is
  named after it (`R-rend2`, `R-rend3` … in the order they are made), and the map leads it back to the one written.
- **What it changes.** Only a document whose order makes such a container: its containers' ids, and what the map
  answers for them. What is played is the same. No input of the corpus makes one (3,609 loaded with their order
  written out), so no output of it changes.

**Cases**: `test/native/test_tb63_container_ids_engine.cpp` in MuseNote's `corelib/verovio`, 4 cases: orders 1, 4 and
10 levels deep hold each id once, their containers named `R-rend2` onwards as made, each leading back to `R`, and play
as before (2 to the power of the levels, a whole note each); an ending named again three times, `E`, `E-rend2`,
`E-rend3`; a plain repeat named as before; the document for playback (without `expandAlways`) the same. On tb.62 (the
recording undone) 3 of the 4 fail; the plain repeat passes, as it must.

**Gate of tb.63** (patch 146, MuseNote plan V3_2_0_93, on tb.62). Native: the suite, 543 cases (18,788 assertions),
and under ASan, integer-divide-by-zero and libc++'s checks 542, no finding, but one timing case over its bound by the
Mac's load (MuseNote W90, RC100: the same work on tb.62, 0.9 to 1.5 s alone); `tool/log_format_audit.py`: 301 engine
sources, 0 calls. A Debug engine (asserts on) over every input: 3,612, all through, and through the frozen readers the
3,392 MusicXML and ABC inputs, all through. Every input loaded with its order written out (3,609): no container made,
no id held twice, the 4,111 copies of sections and endings in 2,052 inputs named the same as on tb.62. Parity against
tb.62: 22,961 outputs, none differs; seeded ids 3,218 of 3,218; every input reads back from its MEI (3,612). The
locator gate: 0 failures. MuseSync's 24 starters: the same. `bar_times.py`: no song breaks a rule. MuseNote's export
gate in every format: exit 0, no song-aspect worse. The frozen readers' whole MEI: the same as tb.62's for the 3,089
songs, the 80 of 3.0.1 and the 194 ABC files.

**Upstream status**: not offered. Upstream's develop (fb66a3829, 2026-11-20) is the same, and has no issue for it.

### 145. A tempo change plays from where it stands in its bar (tb.62)

MuseNote plan V3_2_0_91 (root cause RC189, finding W167). Ours. The engine gave a bar one tempo, the last one met in it,
from the bar's start. `InitMaxMeasureDurationFunctor::VisitMeasureEnd` timed the whole bar by it, and
`InitOnsetOffsetFunctor` and `InitTimemapAdjustNotesFunctor` timed every note, rest and grace of the bar by it.
`GenerateMIDIFunctor::VisitMeasure` wrote it at the bar's first tick, the timemap stamped it on every note of the bar,
and `Measure::EnclosesTime` measured the bar by it. A change at beat 3 so sounded from beat 1, and one at the barline
retimed the whole bar it ends.

- **A bar keeps its tempos** (`Measure`): the one in effect at its start and each change in it, by its score time in
  the bar, adjusted (`midiTempoAdjustment`). Of two at one place the one given last is kept. It answers the tempo at a
  time and the seconds to it, piece by piece.
- **The duration** functor starts a bar's list with the tempo in effect, and adds each `<tempo>` at its start's
  alignment (the layout is done before the timemap; one with no place, at the bar's start). It times the bar piece by
  piece: a multi-bar rest's factor times the whole. The tempo carried on is still the last one met.
- **The notes, rests and graces** are timed by the bar's real time at their score times; an unaccented grace's length
  is set by the tempo where it stands.
- **The MIDI** writes each of the bar's tempos at its own tick. The document no longer writes the score's tempo at tick
  0 itself: written first, it kept the first bar's own tempo there out of the MIDI, which then played the score's
  while the timemap played the bar's. The first bar writes tick 0's.
- **The timemap** stamps a note with the tempo at its onset, and each change in a bar gets its own entry where no note
  may start; a mark that gives the tempo already playing gets none.
- **What it changes.** The MIDI and timemap of 6 songs, from the bar of the change on: All By Myself, Defying Gravity
  (bar 71), The Meeting of the Waters (a 72 the bar's last tempo hid is heard), September Song (60 from quarter 58,
  not 57) and I Remember It Well ×2 (120 for the first 1.5 quarters, then 80). No MEI changes, so no id moves.

**Cases**: `test/native/test_tb62_tempo_within_the_bar_engine.cpp` in MuseNote's `corelib/verovio`, 11 cases: a
change at beat 3 plays from beat 3, in the timemap, the MIDI's tempo and the timemap's tempo; a change at the barline
leaves its bar at the tempo before it; two changes in one bar; of two at one place, the last; a note sounding across a
change; a grace note before a change; the tempo adjustment on every piece; the first bar's own tempo at tick 0; the
element at a time found in the bar that plays then; a mark that gives the tempo already playing adds nothing; and, as
before, a change at a bar's start, a bar with none, a multi-bar rest. With all of the patch undone, 9 of the 11 fail
(the two that pass: what plays as before, and the mark that changes nothing, which tb.61 gives no entry either); each
of its 11 parts undone fails its own case. tb.58's case of a bare
`<sound tempo>` placed by its offset now expects its tempo at its place (quarter 6), not at its bar's start.

**Gate of tb.62** (patch 145, MuseNote plan V3_2_0_91, on tb.61). Native: the suite, 539 cases (18,725 assertions),
and under ASan, integer-divide-by-zero and libc++'s checks 538, no finding; `tool/log_format_audit.py`: 301 engine
sources, 0 calls. A Debug engine (asserts on) over every input: 3,612, all through, and through the frozen readers the
3,392 MusicXML and ABC inputs, all through. Parity against tb.61: 22,961 outputs, 12 differ, the MIDI and timemap of the
6 songs declared; seeded ids 3,218 of 3,218; every input reads back from its MEI (3,612). The locator gate: 0 failures.
MuseSync's 24 starters: the same. `bar_times.py`: no song breaks a rule. MuseNote's export gate in every format: exit 0;
7 song-aspects worse in those 6 songs, each the export's own fault that the tempo now played where it stands shows:
the Humdrum export writes a bar's tempos at its start (MuseNote W176, RC198), and the MusicXML export moves a mark
between its divisions (W177, RC199); the ABC export plays 4 of them better. The frozen readers' whole MEI: the same as
tb.61's for the 3,089 songs, the 80 of 3.0.1 and the 194 ABC files.

**Upstream status**: not offered. Upstream's develop is the same, and has no issue for it.

### 144. The SVG's boxes of text, as upstream writes them now (tb.61)

MuseNote plan V3_2_0_90 (root cause RC197, finding W174). Upstream, cherry-picked: 90fc4d036 (#4565, develop, not yet
released), on ours: the syllable ink bounds of a09acec80 (#4405, not taken), which it reads. With `svgBoundingBoxes` on,
`SvgDeviceContext::DrawSvgBoundingBox` wrote a text's box group inside its `<tspan>`, where SVG allows no `<g>`; gave a
lyric syllable an empty box (`View::DrawSyl` turns its vertical extent off, lyric lines being spaced by the staff
alignment); copied an element's `<title>` (`@label`) into its box group; and looked for a floating element's content
box on the element, not on its current positioner.

- **The boxes** (90fc4d036): `StartBoundingBoxGraphic` writes a text's box group after its `<text>`, in the element that
  holds it, and no `<title>` in a box group; `AddChild` passes over those groups, so what is drawn after a text keeps its
  order; a syllable's box and its text's take their height from the ink of the text; a floating element's content box
  (`svgContentBoundingBoxes`) is its current positioner's.
- **The ink bounds** (ours, from a09acec80): `Syl` keeps `m_drawingTextInkTop`, `m_drawingTextInkBottom` and
  `m_hasDrawingTextInkBounds`, cleared by `Syl::Reset`; `View::DrawSyl` stores them from the text's extent before it
  draws it.
- **What it changes.** The SVG of 3,217 of parity's inputs (3,197 of MuseNote's 3,198 bundled scores, 20 others) and
  nothing else: no MEI, MIDI, timemap, pitch map or id. After MuseNote's
  patcher the page drawn is the same but for what is not drawn (box groups holding a `<title>`, which the patcher left
  in 189 songs' pages until now, and emptied elements written self-closing). Every lyric syllable and its text get a box
  (409,597 each, in 2,661 songs). MuseNote frames a bar by the outline of all the boxes in it, so its taps on bars do
  change where that outline put a bar on the wrong line already (MuseNote W175, RC200, fixed in MuseNote plan
  V3_2_0_92; this entry first said they did not). The SVG grows 7.4 %. What it opens
  for MuseNote's later releases (a lyric followed while it plays, a word tapped) is in MuseNote plan V3_2_0_90.

**Cases**: `test/native/test_tb61_svg_text_boxes_engine.cpp` in MuseNote's `corelib/verovio` (4 cases): a text's box
group is written after its `<text>`, none inside a `<tspan>`, and a note's box is as before; a lyric syllable's box holds
the ink of its text, its baseline within; an element's `<title>` is in its own group, once, and in no box group; with
content boxes a direction has its content box, none without the option. The 4 fail on tb.60. Each part undone fails its
own: the group's place, the title, the syllable's box, the ink bounds stored, the content box's positioner. And V3_2_0_84's
cases read a syllable's drawn rects only (`connectorsOf`: its whole group, its box groups left out).

**Upstream status**: upstream's own (90fc4d036, develop). The ink bounds are a part of upstream's a09acec80; nothing is
offered.

**Gate of tb.61** (patch 144, MuseNote plan V3_2_0_90). Native: the suite, 528 cases (18,558 assertions), and under ASan,
integer-divide-by-zero and libc++'s checks 527 (the RC106 arena case is left out of that build), no finding;
`tool/log_format_audit.py`: 301 engine sources, 0 calls. A Debug engine (asserts on) over every input: 3,612, all
through, and through the frozen readers the 3,392 MusicXML and ABC inputs, all through. Parity against tb.60: 22,961
outputs, 3,217 differ, all SVG, as declared; seeded ids 3,218 of 3,218; every input reads back from its MEI (3,612).
MuseNote's patcher and box parser over the 3,217: the page drawn the same (3,015) or without only what is not drawn
(202), the taps' boxes the same but for 5 bars (W175; boxes compared, no tap run). The locator gate: 0 failures
(every generated id of 501,777 MusicXML notes kept). MuseSync's 24 starters: the same. `bar_times.py`: no song breaks
a rule, as tb.60. MuseNote's export gate
in every format: exit 0, no song-aspect worse. The frozen readers' whole MEI: the same as tb.60's for the 3,089 songs,
the 80 of 3.0.1 and the 194 ABC files.

### 143. A rest marked measure="yes" is a whole-bar rest only where its ticks fill its bar (tb.60)

MuseNote plan V3_2_0_89 (root cause RC196, finding W123). Ours. Patch 70 made a rest with no `<type>` a whole-bar rest
only where its ticks fill its bar, "as `measure="yes"`": a rest marked `measure="yes"` stayed one in any bar. In a bar
its notes do not fill (`metcon="false"`) the engine plays a whole-bar rest for no time
(`LayerElement::GetAlignmentDuration`), so a pickup bar of only such a rest was not played, and the music after it
started early (the probe's C at 0, not 1). Now `measure="yes"` makes a whole-bar rest where `TicksFillTheBar` holds;
elsewhere the rest is one of its ticks' value, as one with no type (`WriteItsTicks`, `ValueOfItsTicks`): the page
shows what plays. A full bar's `measure="yes"` rest is read as before.

**Cases**: `test/native/test_tb60_bar_and_tempo_engine.cpp` in MuseNote's `corelib/verovio`, 2 cases: a pickup of one
beat holding a `measure="yes"` rest (with no type, and with a whole's) plays from the second beat and reads as a
quarter rest; a full bar's stays an mRest. The first fails on tb.59; the rest judged by its ticks undone fails it.

**Upstream status**: not offered. Upstream knows the playback (#3146, open); #3207 (open) proposes an mRest timed by
`@dur.ges`; #4126, in this branch's base, gives a whole-bar element no time in a `metcon="false"` bar.

**Gate of tb.60** (patches 140 to 143, MuseNote plan V3_2_0_89). Native: the suite, 524 cases (18,530 assertions),
and under ASan with libc++'s checks and `-fsanitize=integer-divide-by-zero` 523 (the RC106 arena case is left out of
that build), no finding; `tool/log_format_audit.py`: 301 engine sources, 0 calls. A Debug engine (asserts on) over
every input: 3,612, all through, and through the frozen readers the 3,392 MusicXML and ABC inputs, all through.
Parity against tb.59: 22,961 outputs, none differs; seeded ids 3,218 of 3,218; every input reads back from its MEI
(3,612). The locator gate: 0 failures (every generated id of 501,777 MusicXML notes kept). MuseSync's 24 starters: the
same. `bar_times.py`: 2,650 live songs, none breaks a rule. MuseNote's export gate in every format: exit 0, no
song-aspect worse than tb.59's, the same 6 chant exports refused. The frozen readers' whole MEI: the same as tb.59's
for the 3,089 songs, the 80 of 3.0.1 and the 194 ABC files. Each part undone fails its own case (14 breaks), the frozen
reader's guards under the sanitizer.

### 142. The MusicXML reader measures a full bar by the meter's counts summed (tb.60)

MuseNote plan V3_2_0_89 (root cause RC193, findings W171 and W169). Ours, with the idea of upstream's a9ac27d5c (#4577,
develop, unreleased). `MusicXmlInput`'s full-bar test (`metcon`) worked out the bar's length itself. It multiplied an
additive meter's counts, so 3+2/8 made a bar of six eighths: a full one was marked not full, and its whole-bar rest
played for no time. And it divided by the meter's unit, which a `<time>` with `<beats>` and no `<beat-type>` leaves at
0: undefined behaviour, which ends the process on x86 and gives 0 on ARM, so every bar was marked not full. The clef
placed at the end of the bar before a clef change divided by the same unit (on ARM it stood at the bar's start).

- **The full-bar test** asks `TicksFillTheBar`, the exact rule two other tests of the reader use: the counts summed, a
  `Fraction`, a bar of no known meter never marked.
- **The clef** divides by the unit only where it is a number (`std::max(1, m_meterUnit)`): any value past the bar's
  end does there, as its comment says.
- **The frozen 6.2.0 reader** (`iomusxml620.cpp`, by patch 129's rule): its two divisions give 0 where the unit is 0,
  which is what 6.2.0's gave on ARM, so for a file 6.2.0 read it builds what it built, and it ends the process no
  more. Its multiplied counts are 6.2.0's reading, and stay. Its header names the guards marked "MuseNote patch 142".
- Of #4577 only the sum is ported. Its pick conflicts with this branch's bar time (RC116, patch 97) in two hunks, and
  its removal of the temporary `MeterSig` moves seeded ids, so it is not taken.

**Cases**: 4: a 3+2/8 bar holding a whole-bar rest is full (the next note at 2.5 quarters), and one of five eighths is
not marked; a `<time>` with no `<beat-type>` marks no bar and keeps the clef at the bar's end; the frozen reader reads
that file as 6.2.0 did, with no division by 0 under `-fsanitize=integer-divide-by-zero`; and a scan: `iomusxml.cpp`
divides by `m_meterUnit` nowhere. All but the frozen reader's fail on tb.59; that one fails under the sanitizer with
its guards undone ("division by zero", `iomusxml620.cpp`).

**Upstream status**: the sum is upstream's (a9ac27d5c, #4577, unreleased); the division by 0 is not offered.

### 141. A mark placed past its bar's end makes no time (tb.60)

MuseNote plan V3_2_0_89 (root cause RC5, finding W38). Ours. The aligner gave a mark with a time stamp (words, a
dynamic, a tempo, a chord symbol) past its bar's end an alignment past the right barline, and moved the bar's end out to
it (`MeasureAligner::GetAlignmentAtTime` → `SetMaxTime`). The MIDI and the timemap take the bar's length from there
(`InitMaxMeasureDurationFunctor::VisitMeasureEnd`), so the bar played its notes and then waited. Patch 69 (RC55) keeps
the MusicXML reader's marks inside their bars; files of MEI, Humdrum and ABC, and MuseNote's editor's, still met it.
A time stamp at or past the bar's end now takes the right barline's alignment, as one exactly at the end did: the bar
keeps its length, and the mark is drawn at the barline. Time stamps are aligned after every layer of the measure
(`AlignHorizontallyFunctor::VisitMeasureEnd`), so its end is known.

**Cases**: 2: words six quarters into a 4/4 bar (the next bar at 4 quarters, 2,000 ms, in the timemap and the MIDI);
a dynamic past what a bar not full holds (the bar keeps its two quarters). Both fail on tb.59, and both with the
barline undone.

**Upstream status**: not offered. Upstream's comment there calls it "a tstamp event after the last note".

### 140. One rule for the tempo an element gives (tb.60)

MuseNote plan V3_2_0_89 (root causes RC184 and RC191, findings W162 and W121). Ours. Five places worked out the tempo
a score definition or a `<tempo>` gives, each its own way (`Doc::CalculateTimemap`, `Doc::ExportMIDI`,
`InitMaxMeasureDurationFunctor::VisitScoreDef` and `VisitTempo`, and the MusicXML reader's tempo places of RC182), and
none read `@midi.mspb`. And `Tempo::CalcTempo` took a dot off the unit's denominator, so ♩. = 60 played 80 quarters a
minute, not 90 (upstream's 325a8f220, #3215, 2023, called ×4/3 a dot correct).

- `Tempo::PlaysAt`: `@midi.bpm`, else `@midi.mspb` (60,000,000 ÷ it), else `@mm` in its unit and dots; one of 0 or
  less gives none. The five places call it.
- `CalcTempo`: a dot makes the unit half as long again, and each more dot half the one before it (× 2 − 2^−dots).

**Cases**: 7: ♩. = 60 plays 90 and ♩.. = 60 105, ♩ = 60 and a half at 60 as before, a score definition's too, in the
timemap and the MIDI; `@midi.mspb` plays, the score's and a `<tempo>`'s; `@midi.bpm` before `@midi.mspb` before
`@mm`; a negative `@midi.bpm` and 0 microseconds give none (a `@midi.bpm` of 0 is none by its attribute class
already); the MusicXML reader judges a bare `<sound tempo>` by a dotted mark's tempo; and a scan: no source but
`tempo.cpp` calls `CalcTempo` or reads `@midi.bpm`, `@midi.mspb` or `@mm`. Each fails on tb.59 but the one of 0 or
less, which was written after; each part undone fails its own (the dots, `@midi.mspb`, each guard, each of the six
calls reading for itself).

**Upstream status**: not offered.

### 139. A MusicXML elision is drawn with the symbol its file gives (tb.59)

MuseNote plan V3_2_0_88 (root cause RC190, finding W168). Upstream, cherry-picked: d751fb2ed and 9473d055a (#4446,
6.4.0), and ours on them. MusicXML joins two syllables sung on one note with an `<elision>`, whose content names the
symbol drawn between them: an undertie (‿), a no-break space, a hyphen, an underscore; left empty, the undertie, or the
glyph its `@smufl` names. `MusicXmlInput` gave every elision `@con="b"`, the undertie, whatever the file said: a
no-break space was drawn as an undertie.

- **The elision's symbol** (d751fb2ed, 9473d055a): `ConvertElisionToCon` reads the `<elision>`'s text into `syl@con`:
  a no-break space `s`, `-` and `‐` `d`, `_` `u`, `~` and `˜` `t`, `^` and `ˆ` `c`, `ˇ` `v`, `⁀` and `⁔` `i`, `‿` `b`;
  empty, the `@smufl` glyph's (`lyricsHyphenBaseline` and its non-breaking form `d`, the `lyricsElision` glyphs `b`),
  else `b`; any other text `b`, with a warning. The second commit takes back the first's whitespace parsing, so an
  ASCII space reads as empty (`b`). Each conflicts once, in `ReadMusicXmlHarmony`, on a line the second takes back
  (this branch tests `!rootStep` where upstream tests the harmony's text): kept ours. The net change is upstream's
  final `ConvertElisionToCon`, its declaration and its call.
- **The Humdrum export** (ours, `Tool_mei2hum::parseVerse`): it joined the syllables of one note's verse with a space,
  which the Humdrum reader makes an elision drawn with an undertie. A syllable joined to the next by a space
  (`@con="s"`) is written with `&#160;`, which the reader keeps as one syllable holding a no-break space, drawn the
  same; any other join is written as before.
- **What it changes.** 46 elisions in 11 of MuseNote's songs hold a no-break space: they are drawn with a space, the
  undertie gone, and the syllables spaced so (Carinhoso fits 8 systems for 9, and the ids of what its layout draws,
  none in the MEI, move with the system it loses). 16 more, in 7 songs and Paperback Writer's third, follow a verse
  number ("1."), which the reader makes the verse's label: nothing to join, as before. No object is added: no
  generated id moves, and the MIDI, timemap and pitch map do not change. MuseSync's songs have no elision. The
  Humdrum export of the 11 reads each such join back as one syllable. The frozen 6.2.0 reader (`iomusxml620.cpp`,
  patch 129) is not touched.

**Cases**: `test/native/test_tb59_elisions_engine.cpp` in MuseNote's `corelib/verovio` (8 cases): a no-break-space
elision is `s`, with no undertie drawn; a `@smufl` glyph `lyricsHyphenBaseline` gives `d`; the elisions of two verses
on one note keep their own symbols; a syllable joined by a space comes back from the Humdrum export as one syllable,
with no undertie; and, as before, an empty elision and U+203F are `b`, the undertie drawn; an ASCII space is `b`;
MuseNote's export of a verse number (`<text>2.</text><elision/>`) is a label and one syllable; an undertie elision's
Humdrum round trip is `b`, the undertie drawn. The 4 of RC190 fail on tb.58. Each part undone fails its own: the
symbol not read, the 4 of RC190; the `@smufl` glyph not read, its case; the Humdrum join by a space, its case.

**Upstream status**: upstream's own (d751fb2ed and 9473d055a, in 6.4.0). The Humdrum export's join is this branch's,
not offered.

**Gate of tb.59** (patch 139, MuseNote plan V3_2_0_88). Native: the suite, 510 cases (17,002 assertions), and under
ASan with libc++'s checks 509 (the RC106 arena case is left out of that build), no finding; `tool/log_format_audit.py`:
301 engine sources, 0 calls. A Debug engine (asserts on) over every input: 3,612, all through, and through the frozen
readers the 3,392 MusicXML and ABC inputs, all through. Parity against tb.58: 22,961 outputs, 44 differ, as declared:
the 11 songs' MEI (the score's and the locator's two, each change one `@con` made `s` from `b`, 46 in all) and their
drawings; seeded ids 3,218 of 3,218; every input reads back from its MEI (3,612). The locator gate: 0 failures (every
generated id of 501,777 MusicXML notes kept). MuseSync's 24 starters: the same. MuseNote's export gate in every
format: exit 0, each format's figures the same as tb.58's; one census differs, as declared: Humdrum's syllables, in 10
songs more, each `s` join read back as one syllable. The frozen readers' whole MEI: the same as tb.58's for the 3,089
songs, the 80 of 3.0.1 and the 194 ABC files.

### 138. A tempo a MusicXML file changes with a bare `<sound>` plays (tb.58)

MuseNote plan V3_2_0_86 (root cause RC182, finding W160). Upstream, cherry-picked: bd1515b1a (#4443, 6.4.0) and
5c7736156 (#4503, 6.4.0), and ours on them. MusicXML gives a tempo with `<sound tempo>`: in a `<direction>`, with its
words or metronome mark, or straight under the `<measure>`, a bare sound with no mark on the page. `MusicXmlInput`
read a bare one only in part 1, bar 1, as the score's start tempo (`scoreDef@midi.bpm`); `ReadMusicXmlSound` read no
tempo, so a later bare tempo change was lost and the music played on at the tempo before it.

- **The tempo of a bare `<sound>`** (bd1515b1a, 5c7736156): a `<tempo>` with its `@midi.bpm` and `@tstamp` (the bar's
  time and the sound's `<offset>`), as a direction's is made; a `<sound>` inside a `<direction>` is left to
  `ReadMusicXmlDirection`, which makes its `<tempo>`. Applied as text, their hunk lands in `ReadMultiRestMarks`
  (patch 94 stands where upstream's `ReadMusicXmlSound` ends) and keys a control element by its bar's count where this
  branch keeps its `Measure` (`m_controlElements`): it does not build. Ported into `ReadMusicXmlSound`.
- **Only where it changes the tempo** (ours): the tempos the import makes are kept by bar and `@tstamp`
  (`m_tempoPlaces`: the start tempo before the first bar; each direction's, by its `@midi.bpm` or else
  `Tempo::CalcTempo`; each bare one built), and a bare `<sound tempo>` builds its `<tempo>` only where the tempo in
  effect at its place (`TempoAt`, else `MIDI_TEMPO`) is another. 350 of MuseNote's songs and 1 of MuseSync's hold
  bare `<sound tempo>`s that give their start tempo again, in each part (All Blues); upstream's commits as they are
  would build an object in each and move every id after it, for no change of tempo.
- **Read as a direction's are** (ours): the tempo as a double (with `as_float` a start tempo of 79.9998 was another
  number than the scoreDef's, and built a `<tempo>`), and the offset as an `int` (a `short` held none past 32,767
  divisions: four quarters at 10,080 a quarter).
- **What it changes.** No output of MuseNote's songs or MuseSync's: none of their bare `<sound tempo>`s changes the
  tempo. A user's file that changes its tempo with a bare `<sound>` plays it, from the start of its bar (the engine
  plays a bar at the last tempo met in it, as it does a direction's: MuseNote W167/RC189, open), and its ids after each new tempo move once. The
  frozen 6.2.0 reader (`iomusxml620.cpp`, patch 129) is not touched.

**Cases**: `test/native/test_tb58_sound_tempo_engine.cpp` in MuseNote's `corelib/verovio` (6 cases): a bare tempo
change at bar 3 played from bar 3 (its `<tempo>`, with no text; the MIDI's tempo events; the timemap's bar 4 at 8 s); a
bare tempo at its `<offset>`, and at one past 32,767 divisions; a change written in the second part alone; and, as
before, part 1 bar 1's start tempo, also with a fraction (no `<tempo>`); a bare tempo that gives the tempo in effect,
in each part and after a metronome mark (the MEI the same as without it, ids and all); a direction's `<sound tempo>`
standing at its offset (one `<tempo>`, #4503). The 3 of RC182 fail on tb.57. Each part undone fails its own: no tempo
built, the 3 of RC182; the rule, all 6; a direction's tempo not recorded, the given-again case; #4503's check, the
direction case; `as_float`, the start-tempo case; a `short` offset, the offset case.

**Upstream status**: upstream's own (bd1515b1a and 5c7736156, in 6.4.0). The rule, and the tempo and offset read as a
direction's are, are this branch's, not offered.

**Gate of tb.58** (patch 138, MuseNote plan V3_2_0_86). Native: the suite, 502 cases (16,940 assertions), and under
ASan with libc++'s checks 501 (the RC106 arena case is left out of that build), no finding; `tool/log_format_audit.py`:
301 engine sources, 0 calls. A Debug engine (asserts on) over every input and 4 scores of tempo changes: 3,616, all
through, and through the frozen readers the 3,392 MusicXML and ABC inputs, all through. Parity against tb.57: 22,961
outputs, 0 differ; seeded ids 3,218 of 3,218; every input reads back from its MEI (3,612). The locator gate: 0
failures (every generated id of 501,777 MusicXML notes kept). MuseSync's 24 starters: the same. MuseNote's export gate
in every format: exit 0, no song-aspect worse than tb.57; over the 4 scores of tempo changes, the MusicXML and Humdrum
exports play the same in every aspect. The frozen readers' whole MEI: the same as tb.56's for the 3,089 songs, the 80
of 3.0.1 and the 194 ABC files.

### 137. The Humdrum export writes each staff's program as its instrument code (tb.57)

MuseNote plan V3_2_0_85 (root causes RC176 and RC177; finding W79, its instruments). The MEI-to-Humdrum converter
(`Tool_mei2hum`) wrote a staff's name and abbreviation (`*I"`, `*I'`) but no instrument code, and dropped the program
of the staff's `instrDef@midi.instrnum`. The Humdrum reader turns a code into the staff's General MIDI program
(`HumdrumInput::addInstrumentDefinition`, `HumInstrument::getGM`), and humlib had that direction only: a score's
Humdrum export, read back, played none of the programs the score names.

- **A program's code** (`HumInstrument::getHumdrumForGM`, the reverse of `getGM`). Where the table gives a program
  several codes, the one named after the General MIDI instrument itself (a table of 30: `piano` for 0, `vox` for 52,
  `tromt` for 57, …), else the table's first; none for a program the table lacks (60 of the 128).
  `getGM(getHumdrumForGM(p))` is `p` for the 68 that have one.
- **Each staff's program** (`Tool_mei2hum::parseStaffDef`, `m_staffPrograms`): the `instrDef@midi.instrnum` of the
  first staffDef of its number, else of its staffGrp. Cleared at each conversion.
- **Written** (`writeInstrumentCodes`, on the file as written, the way patch 131 writes its tempo): one line after the
  first `*staff` line, `*I` and the code in each `**kern` or `**mens` spine whose staff has a program with a code, `*`
  in the others. A staff on program 0 that the file gives no name (no `*I"` before the first data; a `*I""` names a
  group) gets none: MIDI plays program 0 where none is said, and the reader names a staff that has no name after its
  code (`getLabelFromInstrumentCode`), a name the score does not show. A staff with no name on another program is
  named so: Humdrum gives no program without a code (MuseNote's owner, 2026-11-20).
- **RC177, an entry at index 0** (`HumInstrument::getGM`, `getName`, `getHumdrum`, each by name and of an instrument
  of its own, and `setGM`): `find` gives the table's first entry 0 and −1 for none, and the six took 0 for none. The
  table's first code, `accor` (the accordion, 21), had no program, name or code, and `setGM` added it a second time.
- **What it changes.** A Humdrum export only: one interpretation line more where a staff has a program with a code,
  so the ids the reader gives by line move after it, in a new export. Read back, such a staff plays its program, in
  an `instrDef` with the `@midi.instrname` the reader writes. No reader changes.

**Cases**: `test/native/test_tb57_humdrum_instruments_engine.cpp` in MuseNote's `corelib/verovio` (8 cases): a staff's
program written as its code and read back; two staves, each in its own spine; a staffGrp's program, the accordion's
(RC177); a staff's code in its own spine only, and the program it starts with; a program with no code, and a staff
with none, written with none; program 0 written only on a staff the file names (a name `*I""` makes a group's, a name
given later); every program's code read back as that program, the accordion by each way in; a converter used twice.
On tb.56, 6 of the 7 that build there fail (the seventh asserts that no code is written, which tb.56 does not); the
round trip needs `getHumdrumForGM`. The program 0 case also failed on the fix as first built, which wrote every code.
Each of the patch's 19 parts undone, under the address, division and overflow sanitizers, fails a case.

**Upstream status**: not offered.

**Gate of tb.57** (patch 137, MuseNote plan V3_2_0_85). Native: the suite, 496 cases (16,866 assertions), and under
ASan with libc++'s checks 495 (the RC106 arena case is left out of that build), no finding; `tool/log_format_audit.py`:
301 engine sources, 0 calls. A Debug engine (asserts on) over every input and every Humdrum export: 6,810, all
through. Parity against tb.56: 22,961 outputs, none differ; seeded ids 3,218 of 3,218; every input reads back from
its MEI (3,612). The locator gate: 0 failures. MuseSync's 24 starters: the same. MuseNote's export gate in every
format: MusicXML and ABC as on tb.56; Humdrum 2,964 songs play the same in every aspect, and 2,727 of the songs
listed for instrument play their programs now (172 left: 122 programs with no code, the format's; 49 songs on
channels Humdrum does not keep; one program out of range). Its census against tb.56: `instrDef` and
`@midi.instrnum` as the score's in 2,371 songs more; `@midi.instrname` new in 2,383, and a staff's name in 887
(3 of them clarinets in B♭, whose name draws its flat as a glyph), both accepted by MuseNote's owner.

### 136. A lyric line ends where the file says, and an empty syllable is no syllable of a word (tb.56)

MuseNote plan V3_2_0_84 (root cause RC172, finding W153). Upstream, cherry-picked: #4339 (92b03ade9, 8497ed330;
6.3.0), #4444 (7d781df87; 6.4.0) and 20c1936cc's verse half (6.4.0). MusicXML ends a lyric line (the line under a
held syllable) with `<extend type="stop"/>` on its last note. `MusicXmlInput::ReadMusicXmlNote` dropped a `<lyric>`
with no `<text>`, so the stop was lost and the line ran on to the note before the next syllable of its verse. MEI ends
a line with an empty syllable on the next note, and the lyric preparation took one for a word's next syllable: a
hyphen to it was not drawn (`View::DrawSylConnector` stops where the next syllable has no box), an empty syllable
could start a hyphen or a line, and the MIDI writer gave it a lyric event of no text.

- **A stop ends its line** (92b03ade9, 7d781df87). The reader holds a note's stops per staff and layer
  (`m_pendingExtenderStops`) and gives the layer's next note or chord an empty syllable in the stop's verse where it
  has no syllable of its own there; a chord's notes are one event. `include/vrv/iomusxml.h`'s one conflicting hunk
  keeps this branch's members and upstream's.
- **An empty syllable is no syllable of a word** (92b03ade9, 7d781df87), ported into
  `PrepareLyricsFunctor::FollowSyl`, where patch 85 (a77c758) moved the following of a syllable: applied as text, the
  rule does not build. A hyphen before an empty syllable ends on its note with no next syllable (`m_nextWordSyl`):
  it is drawn up to that note where there is room for a dash. An empty syllable starts no hyphen and no line. A line
  before it ends on the note before it, as before.
- **No MIDI lyric event for an empty syllable** (92b03ade9; `Syl::IsEmpty` in `GenerateMIDIFunctor::VisitSyl`,
  8497ed330).
- **No verse on a tab group** (20c1936cc's verse half, which patch 121 left for this). The reader as it is cannot reach
  it: a stop is taken by a note or a chord only, and a tab note's element is its tab group. Taken so the code reads as
  upstream's.
- **What it changes.** No MEI of MuseNote's songs or MuseSync's (none has a stop): no id moves. A user's file with
  stops reads the ids after each stop once more (each stop's empty syllable is a new object). 16 songs draw one hyphen
  more where its note leaves room for a dash (at the parity set's scale 15: Kiss Me (capo 3) has no room there); in
  those 16 the layout's own ids move, since each connector drawn builds a temporary `Syl`, which takes a generated id.
  The MIDI of 35 songs loses its 74 empty lyric events and nothing else (the writer passes a secondary tied note's
  syllables and every verse but a note's first, so most empty syllables never wrote one); in 2 of them a lyric changes
  places with the key and time signatures of its tick (the writer's `qsort` calls two meta events of one tick equal;
  tempos are in track 0, which keeps its order). The frozen 6.2.0 readers (`*620*`, patch 129) are not touched.

**Cases**: `test/native/test_tb56_extender_stops_engine.cpp` in MuseNote's `corelib/verovio` (7 cases): a stop ends
its line on its note, and the next note gets an empty syllable; a word's first syllable followed by an empty syllable
on its tied note keeps its hyphen; an empty syllable writes no MIDI lyric event; and, as before, a line with no stop,
a stop whose next note has a syllable of its own, hyphens with an elision and an empty syllable between words, a stop
before a note of a single TAB staff. The 3 of RC172 fail on tb.55. Each change undone fails its own: the stop held for
the next note, the stop case; an empty syllable no word's next syllable, the hyphen case; no MIDI event for an empty
syllable, the MIDI case. The tab guard undone fails none, and none can.

**Upstream status**: upstream's own (#4339 in 6.3.0; #4444 and 20c1936cc in 6.4.0). The port into `FollowSyl` is
this branch's, not offered.

**Gate of tb.56** (patch 136, MuseNote plan V3_2_0_84). Native: the suite, 488 cases (16,658 assertions), and under
ASan with libc++'s checks 485 and, on their own, the 2 that run skips (W154's), no finding; `tool/log_format_audit.py`:
301 engine sources, 0 calls. A Debug engine (asserts on) over every input: 3,612, all through, and through the frozen
readers the 3,392 MusicXML and ABC inputs, all through. Parity against tb.55: 22,961 outputs, 51 differ, each as above
(16 pages, 35 MIDI files); no MEI, timemap or pitch map; seeded ids 3,218 of 3,218; every input reads back from its
MEI (3,612). The locator gate: 0 failures (every generated id of 501,777 MusicXML notes kept). MuseSync's 24
starters: the same. MuseNote's export gate in every format: exit 0, no song-aspect worse than tb.55 (the 2 songs
added since, judged on both engines: none worse); its MusicXML export writes the stop on a line's last note, beside
the empty syllable, which it reads back as before. The frozen readers' whole MEI: the same as tb.54's (tb.55 leaves
them alone) for the 3,089 songs, the 80 of 3.0.1 and the 194 ABC files.

### 135. A bar of a whole-bar rest reads its interpretations as a bar of notes does (tb.55)

MuseNote plan V3_2_0_83 (root cause RC171, finding W79's tempo). `fillContentsOfLayer` reads a bar of a whole-bar rest
in a branch of its own (`hasFullMeasureRest`), which took from its tokens their directions and pedal marks only
(upstream: "Deal with time/clef/key changes in measures with whole-measure rests later"). A `*MM` there was lost (All
By Myself, bar 30: the return to 58, three times in its order), and so were a `*tscale`, an ottava's end (no
`<octave>` was made), a simile, a verse label, a join, the state of the staff and of its dynamics, and a color.

- **One function.** What an interpretation sets for the music after it is read by `handleInterpretationState`, which
  the note loop and that branch call (the note loop's code, moved). The branch has no note to pass: an ottava's end
  takes the notes it kept.
- **What stays.** A clef, key or meter change in such a bar was read already (at the bar's start, and the branch's
  clef compensation), once, and still is (a case holds each).

### 134. A section's starting tempo is played again where the section is entered again at another; the starting tempo is the tempo playing (tb.55)

MuseNote plan V3_2_0_83 (root cause RC170, finding W79's tempo). The first `*MM` went into the scoreDef only ("handled
by scoreDef"), which plays it once: a section that holds it, played again by the expansion list, kept the tempo the
play had reached (Meeting of the Waters, `*>[A,A]`: its second pass kept the rallentando's 132 for 22 beats).

- **Played again where it has to be.** A first `*MM` is also a `<tempo>` of its measure where a section label stands
  above it in its spine, the expansion list the score is played by names that section more than once, and the score
  changes its tempo after its first note (a `*MM` or a `*tscale`): `isStartTempoPlayedAgain`, with the list's labels
  kept in `m_labelsPlayed` beside RC137's `m_labelsInTurn`. Three songs of the catalog (Meeting of the Waters, William
  Tell and v2); elsewhere the scoreDef alone holds it, as before (made for every first `*MM` in a section, it gave 280
  songs and the 104 Humdrum samples a `<tempo>` their play does not need, and the export gate's census 2,900
  differences: the owner chose the narrower rule).
- **The tempo playing.** The starting tempo was not the tempo playing (`m_midibpm`, which a `*tscale` and a tempo text
  take): it stayed the reader's 120 whatever the file's first `*MM`, the tempo taken from a movement's name or the
  default 400 was (`*MM100`, then `*tscale:2`, played 240). It is each of those now. Mensural music reads no `*tscale`:
  its default is left as it was.

### 133. The Humdrum reader starts at the last *MM before the first note (tb.55)

MuseNote plan V3_2_0_83 (root cause RC169, finding W79's tempo). Of two `*MM` before the first note `addMidiTempo`
stopped at the first, while the music plays the last: a score that gives two tempos at its start is exported so (Cello
Suite No. 1, 79.9998 then 72, played its export at 79). The scan goes on to the first note, and the last one counts.

### 132. The Humdrum reader reads a tempo's number whole (tb.55)

MuseNote plan V3_2_0_83 (root cause RC168, finding W79's tempo). `addMidiTempo` read the first `*MM` with `stoi`
(79.9998 read as 79), and `handleTempoChange` rounded a later one to a whole number (`int(x + 0.5)`). Both read it with
its fraction (`^\*MM(\d+\.?\d*)`, `getMatchDouble`): Reality, This Masquerade and v2, Something's Got a Hold on Me.

### 131. The Humdrum export writes the 120 a score with no tempo plays at, where the reader would give another (tb.55)

MuseNote plan V3_2_0_83 (root cause RC167, finding W79's tempo). `Tool_mei2hum` wrote a `*MM` only for a tempo the
score gives, and a score that gives none plays at 120, the engine's tempo for an MEI file without one. The Humdrum
reader gives a file that names none a tempo of its own (`HumdrumInput::addDefaultTempo`, "a basic Renaissance
default": 400 a minute when its lines last more than a half note on average, 280 for mensural music): 16 songs of the
catalog played their Humdrum export at 400 (tb.54).

- **One rule.** The reader's rule is humlib's, `Convert::defaultMidiTempo`, which `addDefaultTempo` asks: the same
  tempos as before.
- **Written where it is needed.** `writeTempoReadOtherwise`, as the file goes out: the converter reads it again for its
  rhythm and, where the rule gives another tempo than 120 and the file names none before its first note, writes
  `*MM120` after the clef, key and meter, above the expansion list and the first label (the start's tempo, no
  section's), in each `**kern` or `**mens` spine as the grid writes a tempo, with the spines of the first line that
  has them (a global comment, such as the grid's note of an underfilled measure, has none). Where the rule gives 120
  the file says nothing, as before: 16 songs of the catalog are written so, and every mensural score.

**Cases**: `test/native/test_tb55_humdrum_tempo_engine.cpp` in MuseNote's `corelib/verovio` (16 cases); the pinned
exports of `test_mei_to_humdrum_engine.cpp` (4) and `test_tb14_N_engine.cpp` (2) hold the `*MM120` line where the
rule gives another tempo (the chord symbols' half notes, none). 12 of the 16 fail on tb.54; the 4 that pass hold what
must not change (no tempo where the reader plays 120; a score's own tempo alone; a section's tempo nothing changes, or
of a section played once, in the scoreDef alone; a clef, key or meter change in a whole-rest bar read once). Each part
of the five, undone once under the address, division and overflow sanitizers, is caught: 16 of 16. Two cases of tb.51
are left out of those runs: they stop at signed overflows tb.53 has already (MuseNote finding W154).

**Upstream status**: not offered (MuseNote's export round trip; 131's shared rule is a move of upstream's code).

**Gate of tb.55** (patches 131 to 135 together, MuseNote plan V3_2_0_83). Native: the suite, 481 cases (16,604
assertions), and under ASan with libc++'s checks 480, no finding. A Debug engine (asserts on) over every input and
every song's Humdrum export: 6,806, all through. Parity: 22,961 outputs, none of tb.54's inputs otherwise (16 new, of
the two songs list 16 added); seeded ids 3,218 of 3,218; every input reads back from its MEI (3,612). The locator gate:
0 failures. MuseSync's 24 starters: the same. MuseNote's export gate in every format: exit 0; the Humdrum export's 23
tempo differences gone; no song-aspect worse than tb.54, 6 better (the tempo marks of Meeting of the Waters, William
Tell and v2, 10,000 Reasons, I'm So Lonesome I Could Cry, Sweet Hour of Prayer); MusicXML and ABC as on tb.54.
Found on the way, not this tag's: W154 (signed overflows where an offset is added to an unset place, `rest.cpp` and
`boundingbox.h`, on tb.53 already) and W155 (an `<sb/>` before the first measure: the export's `*-` has one field).

### 130. A note's accidentals and accidental-marks in the file's order, kept together in a chord, the note sounding by the one next to it (tb.54)

MuseNote plan V3_2_0_81 (root cause RC164, finding W147), upstream #4454 (1d437b90c, 225f86568, 0a2716e22, taken
with `cherry-pick -x`; the `#include` list of `src/iomusxml.cpp` settled by keeping ours and adding `<iterator>`).
`MusicXmlInput::ReadMusicXmlNote` added a note's `<accidental>`s, and its `notations/accidental-mark`s, to the note in
the file's order, while the engine draws a note's accidentals outward from the note in MEI order. MusicXML writes
them left to right, so two accidentals or two marks of one note were drawn the other way round: a note written
flat-sharp showed sharp-flat. And `Accid::AdjustX` left an accidental where it found room on its right also beside
the other accidental of its own note, so in a chord a note's two accidentals could be drawn apart, with others
between them. And a note sounds by its first accidental (`Note::GetChromaticAlteration`), which was the one furthest
from it: an F sharp written natural-sharp played F. Probed on tb.53 (12 written inputs, 300 random chords): nothing
drawn on top of anything; every pair without a natural reversed; 79 of 531 pairs split in the chords.

- **Read from the last to the first.** A note's `<accidental>`s are added from the last one in the file to the first,
  its accidental-marks in reverse document order (`xpath_node_set::sort(true)`). The accidentals are still read
  before the marks, so one accidental with one mark keeps its order. The accidental next to the note is now its
  first, and so its sound, as the page shows.
- **No room taken beside the note's own accidental.** `Accid::AdjustX` keeps the shortcut "enough space on the right"
  for accidentals of other notes only.
- **What stays as it was.** A natural is still drawn next to the note, whatever the order in the file: the rule for
  unisons in `AccidSpaceSort`, which upstream kept (0a2716e22 took back the comparator change of 1d437b90c). One
  accidental per note, a chord's accidentals and an accidental with a mark are drawn, and sound, as before. After the
  patch 61 of the 531 pairs are split, one of them further than before (a six-note chord with three pairs), as upstream
  draws them.
- No song of MuseNote's catalog or of MuseSync's has such a note (MusicXML allows one `<accidental>` per note); no id,
  timemap, MIDI or pitch map of the songs moves. The frozen 6.2.0 reader (`iomusxml620.cpp`, patch 129) is not
  touched.

**Cases**: `test/native/test_tb54_upstream_features_one_engine.cpp` in MuseNote's `corelib/verovio` (8 cases): the
order of two accidentals, alone and in a chord; the sound of an F sharp written natural-sharp; two accidental-marks; a
pair kept together in a chord; and, as before, one accidental per note in a chord, an accidental with a mark and its
sound, a natural next to the note. The five of RC164 fail on tb.53. Each change undone fails its own: the accidentals
read in the file's order, 4 (the sound with them); the marks in document order, 1; the room taken beside a note's own
accidental, 1 (a build of the reading change alone).

**Upstream status**: upstream's own (#4454, merged to develop in 7f9e3651d, 2026-11-18; in no release yet).

**Not taken with it**: 02f360168 (#4573, the overlap check of floating elements without a dynamic cast), adapted to
6.2.0's `Is()`: the 20 largest songs of MuseNote's catalog, each loaded and every page drawn, 5 rounds with the
engines alternating, drew byte for byte the same and took 0.9 % less time in all, inside the spread of one song's runs
(5.6 %). MuseNote finding W148, closed: not taken.

**Gate of tb.54** (patch 130, MuseNote plan V3_2_0_81). Native: the suite, 464 cases (16,420 assertions), and under
ASan with libc++'s checks 463 (16,403), no finding; `tool/log_format_audit.py`: 301 engine sources, 0 calls. A Debug
engine (asserts on) over every input: 3,610, all through, and through the frozen readers the 3,390 MusicXML and ABC
inputs, all through. Parity against tb.53: 22,947 outputs, 0 differ (no song has such a note); seeded ids 3,216 of
3,216; every input reads back from its MEI (3,610). The locator gate: 0 failures (every generated id of 501,573
MusicXML notes kept). MuseSync's 24 starters: the same. MuseNote's export gate in every format: exit 0, no
song-aspect worse than tb.53. The frozen readers' whole MEI: the same as tb.53's for the 3,087 songs, the 80 of 3.0.1
and the 194 ABC files.

### 129. MusicXML and ABC: upstream 6.2.0's readers, kept as they were, for the ids MuseNote 2.1 to 3.0.1 stored (tb.53)

MuseNote plan V3_2_0_80 (root causes RC162 and RC163, findings W99 and W146), ours (bad1637, amended by 8d220a4).
MuseNote 2.1 to 3.0.1 shipped upstream 6.2.0 (43f806031) unpatched, and a mark they stored names its note by the id
6.2.0's reader gave it: with `xmlIdSeed` 1 an id counts the objects built before it. The fork's MusicXML and ABC reader
patches build other objects. Loaded with tb.52, 77 of the catalog's 3,087 songs name their notes otherwise (of their
17,182 notes, 7,418 old ids name no note and 851 another, in 38 songs), and so does every ABC file of the parity set (of
13,374 notes, 11,944 name none and 1,375 another). MEI without ids, the key form of PAE and Humdrum name them as 6.2.0
did.

- **6.2.0's readers beside today's.** `src/iomusxml620.cpp`, `src/ioabc620.cpp` and their headers are upstream's files
  at 6.2.0 inside the namespace `vrv::v620`, where their file-local helpers stay (`parseInts`, which
  `expansionmap.cpp` has too). The option `legacyReaders` ("" by default) set to "6.2.0" reads a MusicXML or ABC load
  with them; any other value is refused (`LoadData` returns false, and logs why). No other load changes.
- **Each load begins as 6.2.0's first load in a process began.** 6.2.0's ABC reader keeps the steps a key alters in a
  variable of the process, and a key with no sharps or flats does not empty it: read after a tune in D, a tune in C
  took D's sharps, as gestural accidentals, objects that move every id after them (40 of the parity set's 194 ABC
  files name their notes otherwise when another was read before them; MuseNote root cause RC163). The frozen reader
  empties it where a load begins; within a file it is carried from tune to tune, as 6.2.0 carried it. What a run of
  3.0.1 had read before a mark was stored, no later load can know (MuseNote finding W146).
- **What they take from the later patches.** Run with every MusicXML and ABC load forced through them, the native
  suite (453 cases) had 21 cases end the process (an assertion, libc++'s checks, a fault), 8 throw out of the engine
  and 2 never come back. MuseNote catches nothing the engine throws, so each would end the app; an old shared bundle
  can bring any file. Each fault is guarded as the patch that mended it guards it, marked "MuseNote patch 129 (from
  patch N)" (patches 8, 11, 15, 17, 24, 27 and 28). Where that guard would build other objects for a file 6.2.0 read,
  it does not:
  - an ABC group of elements with no note among them (two changes of clef in a row) goes to the layer alone, and the
    beam 6.2.0 made for it is still made: its id counts in every id after it;
  - an ABC rest or space of length 0 is 0 long, as the division by it gave on arm64; a length too long for an int
    (it comes out below zero) counts no dots, and the smallest int is divided by as before;
  - an ABC `[|:` is still a field named "|" up to its "]"; only a field with no "]" ends at the end of its line;
  - a later ABC tune whose X names no number is read into the tune before it, as 6.2.0 read it (a first one is
    begun: 6.2.0 ended the process);
  - a MusicXML repeat writes the order of play up to past what the engine follows (`OrderOfPlay::s_maxCost`), and such
    an order is refused whole, as the live reader's is (`times="100000000"` never came back); and the order is built
    once, where each reference added copied it whole (a long order took the square of its length), the same order;
  - a MusicXML staff with no `<staffDef>` is given one of five lines (a part that begins with a note had none, but
    the one staff of a score of one part, which 6.2.0 gave one, and the engine read the one that was not there).

  Two change what a file 6.2.0 read holds, and no id: a tuplet that waits for its notes at such a group of elements
  is kept with them (6.2.0 deleted it with its notes, and the line's lyrics then read notes that were gone), and a
  note of a part that begins with a note takes no octave from past the end of the octave-line table. One changes the
  objects of a file 6.2.0 read: an `I:decoration` that names no sign, where 6.2.0 took the sign from past the end of
  its text; the sign stays "!".
- **Measured.** Upstream 6.2.0's native library as MuseNote 3.0.1 shipped it (built from the monorepo at 04dfe261,
  loaded with 3.0.1's options) against tb.53 with the legacy readers, every note by its position: the catalog's 3,087
  songs (496,454 notes), the 80 songs 3.0.1 bundled (11,361) and the 194 ABC files of the parity set (13,374, 6.2.0
  reading each in a process of its own): every id the same.

**Cases**: `test/native/test_tb53_legacy_readers_engine.cpp` in MuseNote's `corelib/verovio` (9 cases): the ids of
two catalog songs and two ABC files pinned from 6.2.0's own load, a format the readers do not read, a release that is
not kept, the state an ABC load begins with, and an input that reaches each guard. 5 of the first 6 fail on tb.52 (the
sixth holds what does not change). Each part broken once, under the address, division and overflow sanitizers, is
caught: the dispatch (5 breaks) and the guards and the state a load begins with (37 of 38); the 38th, the order built
once, removes time only (copied for each reference, the three cases take 160 s under the sanitizers, built once 32 s),
which no case without a clock holds.

**Upstream status**: not offered (MuseNote's own ids).

**Gate of tb.53** (patch 129, MuseNote plan V3_2_0_80). Native: the suite, 457 cases (16,360 assertions), and under
ASan 456 (16,343), no finding; the 9 cases of `test/native/test_tb53_legacy_readers_engine.cpp` under the address,
division and overflow sanitizers too. Every native case once more with every MusicXML and ABC load forced through the
frozen readers (ASan, libc++'s checks, asserts): no crash, hang, exception or report. A Debug engine (asserts on) over
every input: 3,610, all through, and through the legacy readers the 3,390 MusicXML and ABC inputs, all through.
Parity: 22,947 outputs, 0 differ (the canonical load is untouched); seeded ids 3,216 of 3,216; every input reads back
from its MEI (3,610). The locator gate: 0 failures. MuseSync's 24 starters: the same. MuseNote's export gate in every
format: exit 0, no song-aspect worse than tb.52. The legacy-ids gate: every note keeps 6.2.0's id (496,454, 11,361
and 13,374). The frozen readers' whole MEI with the guards against without them: the same for all 3,361 files, but
for its timestamps.

### 128. A rest inside a tab group is timed by its group (tb.52)

MuseNote plan V3_2_0_78 (root cause RC156, finding W140), ours (550b604). `InitOnsetOffsetFunctor` timed a rest inside a
tabGrp twice: the group's end added the group's duration, and the rest, visited as a layer element of its own, added
its own as well, so what followed it was played late and the bar ran long (an MEI guitar-tab file's
`<tabGrp dur="4"><tabDurSym/><rest/></tabGrp>`: the next note at quarter 3, not 2). Upstream has it from 6.2.0 to
develop; its e2f797f22 (patch 121) puts such a rest into each rest of a single TAB staff from MusicXML, so this patch
comes before it. A rest in a tab group now takes its group's time, as the group's notes do, and adds none.

### 127. A `<chord/>` note whose chord is not found is deleted (tb.52)

MuseNote plan V3_2_0_78 (root cause RC155, finding W126), ours (8866238), crediting upstream f1998d2b0 (6.4.0): patch
28 returned from a `<chord/>` note whose chord the reader could not find ("Chord starting point has not been found")
without deleting the note it built. That commit's `delete note;` alone: its other half passes over a chord note after
a rest at a measure's start in another way, which builds other objects and moves ids; patch 28 already reads that case.

### 126. A direction's voice does not move the voice-less notes after it (tb.52)

MuseNote plan V3_2_0_78 (root cause RC154, finding W125); upstream 53584d697 (develop), cherry-picked.
`ReadMusicXmlDirection` let a direction's `<voice>` select the current layer, so the voice-less notes after it went to
that voice's layer (patch 95, RC112, sends back a note that names its own voice; one that names none stayed).

### 125. Nested slurs are adjusted innermost first (tb.52)

MuseNote plan V3_2_0_78 (root cause RC153, finding W139); upstream eb00ec45a (develop), cherry-picked onto patch 91:
both keep the outer slurs in the order of the positioners (patch 91's code and comment are kept in the two conflicting
hunks), and upstream's stable sort, innermost first, is taken. In document order an outer slur was placed before the
slur inside it had risen over its own inner one, and was drawn through it (three nested slurs, the inner over high
notes: 41 units of overlap; now clear by 38).

### 124. A Humdrum trill line that ends at a grace chord names the chord (tb.52)

MuseNote plan V3_2_0_78 (root cause RC152, finding W138); upstream 828f7264d (develop), cherry-picked. `addTrill` ended
the extension line at a grace token by a note id; a grace chord's id is a chord's, so the line named an element that
does not exist and was not drawn.

### 123. A Humdrum ornament follows its note above or below, to a staff the score has (tb.52)

MuseNote plan V3_2_0_78 (root cause RC151, findings W137, W127). Upstream 992d2e644 (6.4.0), cherry-picked:
`getNoteStaff` looked for the above/below mark after lowercase pitch letters only, so the ornaments of a note below
middle C stayed home while the note moved. And ours (d50c0fe): it returned the note's staff plus or minus one with no
bound: on the top staff an ornament marked above got staff 0, and with 992d2e644 one marked below on the bottom staff
got one past the last, while the note stays on its own. The staff is now one the score has, as a hairpin's already is.

### 122. Humdrum unpitched notes are not taken for errors (tb.52)

MuseNote plan V3_2_0_78 (root cause RC150, finding W136); upstream 2fee90407 (6.3.0, its issue 4350), cherry-picked:
an unpitched note (`R`) on a `*clefX` staff was coloured as an error, and a chord's unpitched notes were placed on one
line.

### 121. A TAB staff's content is built as a TAB staff's (tb.52)

MuseNote plan V3_2_0_78 (root cause RC149, finding W135). Upstream, cherry-picked: e2f797f22 (6.3.0) keeps the rests
of a part of a single TAB staff, which were dropped (each a `<rest>` in its tabGrp, timed by its group: patch 128);
d7b74259b (6.4.0) has an arpeggio name every note of a tab chord, not the first; 90a440db7 (6.4.0) gives a stemless
tab note no duration sign; 20c1936cc (6.4.0), its articulation half: a note's `<articulations>` are not given to its
tabGrp, which holds none (its verse half guards the verses upstream adds at lyric extender stops, 92b03ade9, which this
branch does not have). And ours (cac6aa3), the same class: a `<technical>` mark other than a string, fret, fingering or
thumb position (a hammer-on, a bend, a harmonic) went the same way, refused by the tabGrp with an error and lost to
memory; it is left out as an articulation is. Upstream develop still does.

### 120. An MEI grace group may stand in a tuplet (tb.52)

MuseNote plan V3_2_0_78 (root cause RC148, finding W134); upstream 0b4b78a9b (6.4.0), cherry-picked: the MEI reader
refused a `<graceGrp>` inside a `<tuplet>`, and its grace notes were dropped.

### 119. Two clefs at one place keep the file's order (tb.52)

MuseNote plan V3_2_0_78 (root cause RC147, finding W133); upstream e2e5cd302 (6.4.0), cherry-picked: a clef inserted
after an element inside a chord or a beam was recorded at the wrong time, and one inserted before a measure's first
element was recorded at all, so a second clef at the same place went before the first.

### 118. A tuplet whose notations are not printed is drawn with none (tb.52)

MuseNote plan V3_2_0_78 (root cause RC146, finding W132); upstream e2c687382 (6.3.0), cherry-picked: the `print-object`
of the `<notations>` holding a tuplet's start was not read, so a hidden tuplet was drawn with its number and bracket.

### 117. An unpitched note on the percussion channel plays its instrument's key (tb.52)

MuseNote plan V3_2_0_78 (root cause RC145, finding W131); upstream 3d744d933 (6.4.0), cherry-picked: an unpitched note
got its place on the staff only, so the MIDI writer played every percussion note at key 0. For a part on MIDI channel
10, the key of its instrument's `<midi-unpitched>` is its `@pnum`, played untransposed and untuned; patch 6 records it,
so the pitch map has it. The drawing is the same (unpitched notes still compare alike).

### 116. A circle-x notehead is drawn as one (tb.52)

MuseNote plan V3_2_0_78 (root cause RC144, finding W130); upstream 378720075, 0c9330162, 60a4472dc (6.4.0),
cherry-picked (CHANGELOG.md left out): `circle-x` was mapped to a slash; it is noteheadCircleX. They also map
`triangle` to `isotriangle` in place of `rtriangle`: the MEI value only. Neither is drawn: `GetNoteheadGlyph` has the
triangle cases commented out (here and upstream to develop), and the font data has no triangle glyph (MuseNote RC157,
W141, open).

### 115. A no-chord shows what its file shows (tb.52)

MuseNote plan V3_2_0_78 (root cause RC143, finding W129); upstream ede5a0f20 (6.4.0), cherry-picked (CHANGELOG.md left
out): `root-step@text` and, for the kind "none", `kind@text` were not read, so a "C" was drawn where the file shows
"N.C." or nothing.

### 114. A breath mark or caesura stands at the end of its note (tb.52)

MuseNote plan V3_2_0_78 (root cause RC142, finding W128); upstream 44c85a898 and 75df1a822 (6.3.0), cherry-picked: a
MusicXML `<breath-mark>` or `<caesura>` was placed at its note's start plus half a beat, so after a note longer than a
beat it stood in the note's middle. It is placed at the note's end.

**Gate of tb.52** (patches 114 to 128 together, MuseNote plan V3_2_0_78). Native: the 16 cases of
`test/native/test_tb52_upstream_round_two_engine.cpp` fail on tb.51 where they test a fix, but RC155's, whose fix is
shown by `leaks --atExit` on its case (18 leaks on tb.51, none on tb.52); each of the commits, undone alone, is caught
by its own case (992d2e644 undone with patch 123's bound on it, by its subcase); the suite, 448 cases (15,954
assertions), and under ASan 447 (15,937), no finding; a Debug engine (asserts on) over every input: 3,610, all through.
Parity: 107 of 22,947 outputs differ, all of 27 songs (breath marks in 7, caesuras in 11, no-chords in 8, a triangle
notehead's value in Honky-Tonk Woman: their MEI, its locator copies, and page 1 of 26 of them); no generated id moves,
no timemap, MIDI or pitch map changes; seeded ids 3,216 of 3,216; every input reads back from its MEI. The locator
gate: 0 failures. MuseNote's export gate in every format, with its MusicXML export's breath and caesura rule moved with
patch 114 (it found such a mark's note by this branch's old placement): Cambalache's four no-chords, now empty, are not
exported (declared); its four reader guards give tb.51's results; MuseSync's 24 starters play the same.

### 113. Order of play: the part after the part played before is found past what plays nothing (tb.51)

MuseNote plan V3_2_0_77 (root cause RC139, finding W79). `ExpansionMap::Expand` moves a part the order names for the
first time to just after the part played before it, where the element after that part is another one. It took the very
next element only: a system break, a page break or a score definition there left the part where it is written, and the
score played it out of its turn. I Saw Her Standing There (an `<sb/>` after bar 44) played its endings 43, 44, 45 where
its order says 44, 43, 45. Those elements, which play nothing, are looked past. Upstream's line is the same at 6.4.1
(renamed `IsAnyOf`: a textual conflict at the base move, nothing more).

### 112. Humdrum reader: brackets played in turn are no two endings; a change stays in its ending; a disjunct tie read end first (tb.51)

MuseNote plan V3_2_0_77 (root causes RC137, RC140 and RC141, finding W79).

- **RC137.** `inDifferentEndings`, `atEndingBoundaryStart` and `atEndingBoundaryEnd` judged two sections different
  endings by the numbers their labels end in alone. An ending a file draws as two brackets is two sections, labelled by
  their places (B1, B2), and a tie from the first bracket into the second, which the expansion list plays right after
  it, was broken: its note struck again (Crying In The Chapel, Coconuts, Here I Am Lord). One check for the three,
  `endingsApart`: the numbers differ, and the primary expansion list never plays the second right after the first. The
  pairs are read by `prepareSections`, as `storeExpansionLists` takes the list (the one before the first data line, or
  the primary of several); the list's parsing is shared, `readExpansionList`. A tie hanging at such a bracket's edge is
  drawn as any tie with no other end is.
- **RC140.** `addSystemClefKeyTimeChange` added a change's score definition to the enclosing section: inside an ending
  it landed after the ending, whose later measures kept the meter before, and a whole-measure rest there took that
  meter's length (The Fool On The Hill, Bohemian Rhapsody; eight more drew the change after the ending). It is inserted
  right before its measure, in the measure's container, once `setupSystemMeasure` has placed the measure.
- **RC141.** `processHangingTieStart` looked for a tie's end read first, in an earlier layer of the measure, by time
  alone (upstream's note there: "deal with disjunct ties as well"), and a disjunct tie's notes are apart: both were left
  hanging. A disjunct start (`[[`, `__`) takes a disjunct end (`]]`, `__`) of its pitch that comes after it.

### 111. Humdrum export: a tie whose notes are apart is disjunct; a measure as long as the engine plays it (tb.51)

MuseNote plan V3_2_0_77 (root causes RC136 and RC138, finding W79).

- **RC136.** `Tool_mei2hum` wrote every tie `[` and `]`. The Humdrum reader joins those only where the second note
  starts as the first ends (`processTieEnd`): a tie across a rest or a space was broken in two, and its second note
  struck again (Superstar, Birdland, A-Tisket, Chaka Khan, Good Riddance, Long Cool Woman, Stop and Stare). A tie's ends
  are kept as their notes are written (`markTiesApart`, called from `parseNote`: when its start ends, when its end
  starts; a grace note takes no time); once both are known and they differ, both marks are made a disjunct tie's, `[[`
  and `]]` (a middle `__`): the note being written in its own token, the other in the token it was written as, found by
  `keepId`'s id. `keepId` keeps a chord's notes by their places, so a chord needs no id of its own for it.
- **RC138.** The converter timed a measure by its meter, where the engine times it by what it holds. In a measure its
  meter does not fill (`@metcon="false"`) the engine gives a whole-measure rest no time
  (`LayerElement::GetAlignmentDuration`); it was written as long as the meter, and the space after it as well (Viva la
  Vida, Guantanamera, Apologize and five more, all files of a forward past the barline: the measure came back a bar
  longer each pass). Such a rest is written over the plain space after it in its layer, as long as it; with no space
  after it, it is not written, and the filler of its layer or of its staff is the rest, seen as it was
  (`m_untimedRests`). `parseMeasure` makes a measure as long as its longest staff and fills each shorter staff once to
  it: it filled them to the meter (a pickup no staff fills came back as long as the meter; and beside a staff longer
  than the meter a shorter one had two fillers).

All three, measured by MuseNote's export gate over every song, the Humdrum export read back by the engine, against
tb.50: songs whose notes or times differ 22 to 0 (7 live to 0), how long 22 to 0, how loud 11 to 1, channel 12 to 2;
tempo and instrument unchanged; no song differs anew in any aspect. Parity: 2 of 22,947 outputs differ, I Saw Her
Standing There's MIDI and timemap (patch 113: its endings in its order's turn); no Humdrum sample's MEI changes; seeded
ids 3,216 of 3,216; every input reads back from its MEI. None of the six functions changes upstream at 6.3.0, 6.4.0,
6.4.1 or on develop.

**Cases**: `test/native/test_tb51_humdrum_last_kinds_engine.cpp` (10 cases): a tie across a space at the barline and
across a rest, a middle apart on either side, the second note of a chord with no id, a tie whose end is written first
in an earlier layer, a grace tied to its note (must stay plain); a tie from one bracket of an ending into the next, a
tie hanging at such a bracket's edge, the primary of two expansion lists; a whole-measure rest over the space after it
(a measure of the meter and one of half), a pickup's rest on another staff and in another layer, a measure of space
there, a pickup of unequal staves tied into the next measure, a staff longer than the meter; endings written 2, 1, 3
with a system break, a page break, a score definition before the last; a meter change inside an ending and at a
section's start. On tb.50 eight fail (41 checks); the two must-not-change cases pass. Twenty-nine breaks, each part of
the three patches alone: every one caught.

### 110. Humdrum reader: a merged tuplet ends where its second part does; a tremolo of tuplet strokes has their count (tb.50)

MuseNote plan V3_2_0_76 (root causes RC135 and RC132, finding W79). `HumdrumInput::mergeTupletsCuttingBeam` renumbered
the tuplets after a merge from two elements on: a second tuplet of one element (a space of a tuplet's value after a
beam's first notes, which patch 109 now writes) kept its end's old number, the merged tuplet ended under none, and it was
opened around the beam, the beam's notes after it losing their length (Your Song v2: 784 notes otherwise with patch 109
alone, none with this). Its end is renumbered too. And a tremolo the reader makes of strokes of a tuplet's value (12,
24...) is given their count, `@num`, as the MIDI writer reads it: its `@unitdur`, a power of two, made fewer strokes.

### 109. Humdrum export: what a container holds keeps its time; tremolos, tempos and arpeggios written (tb.50)

MuseNote plan V3_2_0_76 (root causes RC131 to RC134, finding W79).

- **RC131.** `Tool_mei2hum` read a layer's content with a list of its own in the layer, the beam and the tuplet, and
  dropped what a list lacked, with its time and a warning only: a space in a tuplet or a beam, a beam in a beam, an
  `mSpace` (Superstar, Boogie Woogie, Give Me One Reason, Fatback). One dispatch now, `parseLayerElement`; a beam in a
  beam stacks its starts and ends, its container's end deferred as a tuplet's is; a space takes no beam mark (a beam
  started on a space a reader does not draw); an `mSpace`, and a rest the score does not draw (`@visible="false"`), is
  a rest not drawn (`ryy`).
- **RC132.** A tremolo had no case, and was dropped (Le mille bolle blu). `parseTremolo` writes it with `Tool_tremolo`'s
  markup, as `GenerateMIDIFunctor::VisitBTrem` plays it: a bowed tremolo `@N@` from its `@num`, an enclosing tuplet's
  num, its `@unitdur`, or its note's value and slashes (`BTrem::CalcIndividualNoteDuration`); a fingered one `@@N@@`, its
  two notes halved, as the engine times them. The file is read again, and `Tool_tremolo` writes the strokes. In
  `Tool_tremolo`: the strokes' beams are counted from the beams open where the note stands (`getOpenBeamCount`), the
  note's own starts and ends kept (in a beam of the score the strokes' beams did not close, and a reader lost the beams
  from there); each tremolo has its own `*tremolo` and `*Xtremolo` (one went from a spine's first tremolo to its last,
  and plain beamed pairs of one pitch between were read as tremolos). `HumdrumFileBase::insertNullInterpretationLineAbove`
  passes over lines with no spines: a global comment at a tremolo's end (a system break) was copied for the new line's
  fields, a line of one field, and the file could not be read.
- **RC133.** `parseTempo` read a tempo's `@bpm` and `@mspb`, which MEI does not have: `@midi.bpm`, then `@midi.mspb`
  (60,000,000 / mspb; it was multiplied). A tempo the MusicXML reader writes was never written (William Tell).
- **RC134.** `buildIdLinkMap` linked a control event by `@startid` only: an `<arpeg>` given by `@plist` alone, as the
  MusicXML reader writes one, is linked to each element it names (Ashokan Farewell, Help!, Money Money Money).

Both, measured by MuseNote's export gate over every song, the Humdrum export read back by the engine, against tb.49:
songs whose notes or times differ 45 to 22 (25 live to 7), tempo 119 to 23, how long 45 to 22, how loud and channel
better by 12 and 14; counted note by note, no song worse, 29 better, 23 now as the song; MusicXML and ABC unchanged.
Parity: 2 of 22,947 outputs differ, the locator dumps of two of the parity set's damaged Humdrum samples (written by the
6.2.0 converter: All You Need Is Love, The Imperial March), their tuplets now inside the beam; the locator gate's 8
notes of All You Need Is Love's measure 6 with them. Seeded ids 3,216 of 3,216; every input reads back from its MEI.

**Cases**: `test/native/test_tb50_humdrum_kept_engine.cpp` (8 cases): a space in a tuplet and in a beam, a beam in a
beam (in the middle, first and last), a beam starting with a space, a bar of space; hidden rests; tremolos (an eighth
in no beam, a quarter's chord, in a beam and at its end, @num 3, fingered), each read back as the MIDI plays it, and
drawn as a tremolo again; a *tremolo for each of two tremolos, one before a system break; tempos by @midi.bpm and
@midi.mspb; an arpeggio by @plist; Your Song's beam; must not change: plain beams and tuplets, a tempo in @mm, a chord
with no arpeggio, six triplets in one beam. On tb.49 seven fail. Sixteen breaks, each caught. Three cases of
`test_mei_to_humdrum_engine.cpp` that pinned the lost bar of an `mSpace` now hold its rest, and play as their scores.

Not handled (drawing only; each played right; MuseNote W122): a tremolo sharing a beam with other notes is not folded
by the reader (`checkForTremolo` takes whole beam groups); an unmeasured tremolo is written as its note; a fingered
tremolo with neither `@unitdur` nor `@beams` as its two notes, halved. The MIDI writer reads no `@midi.mspb` (W121).

### 108. getMIDIValuesForElement builds the timemap of the document it reads (tb.49)

MuseNote plan V3_2_0_75 (root cause RC130, finding W119); upstream ad1570a6d (develop, after 6.4.1), cherry-picked.
`Toolkit::GetMIDIValuesForElement` read the document for playback (`m_midiDoc`) and, where it had no timemap, built
the timemap of the loaded document (`m_doc`): where the document for playback is a copy (a score with no order of its
own), its values were empty until a timemap had been rendered. MuseNote's `noteDetail` asks it first. The other timed
queries (`GetElementsAtTime`, `GetTimeForElement`, `GetTimesForElement`) already build on the document they read.

### 107. A bow tremolo's count of notes, and a tablature note's course, ask for no memory past what is played (tb.49)

MuseNote plan V3_2_0_75 (root cause RC129, finding W118). Upstream 61866183d (6.4.0), cherry-picked: the MIDI writer
expanded a bow tremolo into a list of notes as long as a count it worked out unchecked (negative or huge for a secondary
tied note, a note shortened by graces, a huge `@num`, a mensural unit), and the list asked for memory until the process
ended; secondary tied notes are now passed over, `@num` is held to 256, and a unit below a 2048th is not expanded. And
ours (8a2125c), the same class found by the audit: `VisitNote` resized the tablature hold list to the note's course, a
number the file gives (MusicXML `<string>`, MEI `@tab.course`; upstream develop still does), so a course of
2,000,000,000 ended the process the same way. The held notes are kept by course in a `std::map`, walked in course order
as the vector was; a course with no note held has no entry where the vector had one of pitch 0, which every walk
passed over, so the MIDI written is the same.

### 106. The MIDI writer keeps octave lines by span (tb.49)

MuseNote plan V3_2_0_75 (root cause RC128, finding W117); upstream c8582c622 (develop, after 6.4.1), cherry-picked.
`GenerateMIDIFunctor::HandleOctave` started a line at the first element of its layer at or after its start, its end not
looked at, and ended or started one line at each element: a layer with nothing inside a line had the next note after it
moved, and of two lines ending on one note the second stayed on. Every line of the layer that ends before the element
now ends, and every line that holds it starts; a grace comes before the note it shares its place with. Patch 6 records
the pitch the MIDI plays, so the pitch map has the same pitches.

### 105. Each staff's visibility is its own <staff-details> (tb.49)

MuseNote plan V3_2_0_75 (root cause RC127, finding W116); upstream 8339461f8 (6.4.0), cherry-picked.
`ReadMusicXmlMeasure` set every staff's visibility from the part's first `<staff-details>`: hiding staff 2 hid staff 1
and its notes. Each staff now reads the `<staff-details>` of its number, else one with no number. The same cause, not
mended here (MuseNote's W120, its own plan): mid-score `<key>` and `<time>` are read from the first part only and set
for every staff.

### 104. A grace's slash by its value, and a direction's offset in an int (tb.49)

MuseNote plan V3_2_0_75 (root cause RC126, finding W115). Upstream 8300807c9 (6.3.0), cherry-picked: `grace@slash`
was read by its presence, so `slash="no"` made a slashed grace, played before the beat. Upstream af2adb2a7 (6.4.0),
its direction half by hand: a direction's `<offset>` was read into a `short`, and one past 32,767 divisions wrapped.
(Its other half reads the offset of a `<sound>`'s tempo, which 6.4.0 added and this branch does not have.) The class
audited: every other yes/no attribute is read with `as_bool()`; every other `short` holds a staff, voice, line or
number, no count of divisions.

### 103. The staff a cross-staff note is on, for its notations and its octave (tb.49)

MuseNote plan V3_2_0_75 (root cause RC125, finding W114). Upstream 6d5d4f85a (6.3.0; by hand: the marks stay filed by
the bar they were read in, patch 68), 15c17a299 and 2387e3807 (6.4.0), cherry-picked: the MusicXML reader took a
cross-staff note's staff from its layer for its notations (fingering, breath, caesura, dynamics, fermata, glissando,
mordents, trill, turn), for the octave-shift that sets its written octave (under an 8va on its own staff it was drawn
an octave off), and for whether it gets `@oct.ges` (with only its layer's staff shifted it was played at that shift).
And ours (3e58a6a): upstream reads `m_octDis` at the note's `<staff>` whatever it names, past the vector's end for a
staff the score does not have (tb.9 closed the same read for an octave-shift); such a note is drawn on its layer's
staff, so its notations and octave are now that staff's.

**Gate of tb.49** (patches 103 to 108 together, MuseNote plan V3_2_0_75). Native: the cases of
`test/native/test_tb49_upstream_fixes_engine.cpp` fail on tb.48 where they test a fix (the tremolo of `@num` 100,000
plays 100,000 notes; the course of 2,000,000,000 passed 2 GB under a watchdog and was stopped), and each of the eleven
commits, undone alone, is caught by its own case (our bound of patch 103 also stops the hardened ASan build, in
`ReadMusicXmlNote`); the suite, 414 cases (15,152 assertions), and under ASan 413 (15,135), no finding. Parity: 14 of
22,940 outputs differ, all of three songs: Sing (MEI, page, MIDI, timemap: its 14 graces marked `slash="no"` are `acc`,
patch 104) and both versions of Non, je ne regrette rien (MEI, page: the "rall." where its file's offset of -70,400
divisions puts it, before the song, so at the left barline of bar 1; tb.48 read the offset wrapped, bar 21. The file is
wrong: MuseNote corrects it as its v3). No generated id moves; seeded ids 3,215 of 3,215; every input reads back from
its MEI. The locator gate: 28 failures, one change, Sing's 14 graces in both MusicXML kinds, their position and id kept
and their fingerprint's grace kind `unacc` to `acc`: the declared change, accepted by the owner (2026-11-19); a mark
stored by id finds them, one stored by position and fingerprint (development builds only) does not. MuseNote's export
gate in every format and its four reader guards give tb.48's results; MuseSync's 24 starters play the same. A Debug
engine (asserts on) over every input: 3,609, all through.

### 102. Humdrum export: a grace note keeps its kind, and a grace chord is a grace (tb.48)

MuseNote plan V3_2_0_73 (root cause RC122, finding W79). `Tool_mei2hum::parseNote` wrote every grace `q`, and the
Humdrum reader reads `q` as a grace before the beat (`GRACE_unacc`) and `qq` as one on it (`GRACE_acc`; humlib: "qq
means a grace note on the beat, and q means a grace note before the beat"). An MEI `@grace="acc"`, played on the beat,
came back before it, and the notes around it moved (Radetzky-Marsch, Under the Bridge, Three Little Birds). An `acc`
grace is now written `qq`; any other grace is still `q`. And a chord that is a grace by its own `@grace`, its notes
saying none (as the MusicXML reader makes one), was written as a plain chord, with its duration, in the place of the
note it stands before (Musetta's Waltz: `8e 8f` took an eighth and carried the bar's chord symbol). Its notes now take
the chord's `@grace`, `parseChord` queues it with the grace notes, and the queue writes it as a grace token
(`addGraceToken`), as it writes a grace note. (The mensural twins are left as they are. A grace written on a chord's
notes only, the chord plain, is not handled; the MusicXML reader never writes it, and no song has it.)

Measured by MuseNote's export gate over every song, the Humdrum export read back by the engine, against tb.47: 16
exports change, each a song with an `acc` grace; songs whose notes or times differ 60 to 45, how loud 154 to 139,
channel 165 to 153; no song worse in any aspect; 15 better. Parity: 0 of 22,940 outputs differ (no reader or drawing
changes); seeded ids 3,215 of 3,215; every input reads back from its MEI.

**Cases**: `test/native/test_tb48_humdrum_grace_kinds_engine.cpp`:
- an eighth grace before a note, `acc` and `unacc`: written `qq` and `q`, the Humdrum read back playing as the MEI;
- a chord that is a grace by its own `@grace`, `acc` and `unacc`: one grace token, the note after it in its place;
- must not change: a chord that is no grace, written with its time.
The first two fail on tb.47. Each part broken and caught: every grace `q`; the chord's notes not taking its grace (the
queue is then written again from within itself, and the run ends); the chord not queued; the chord written as a data
token.

### 101. Humdrum export: only a tie is a tie's middle (tb.47)

MuseNote plan V3_2_0_72 (root cause RC121, finding W79). `Tool_mei2hum::parseTieStart` took any link ending at a tie's
start note for a tie arriving there (a tie's middle, written `_` by `parseTieStop`), and `parseTieStop` any link starting
at its end note for one leaving. A slur ending where a tie starts lost the tie's start `[`, one starting where it ends
lost its end `]`, and a reader of the Humdrum struck the held note again (A Teenager in Love). Only a tie is taken so
now.

### 100. Humdrum export: a layer number a staff has no layer of is a rest not seen (tb.47)

MuseNote plan V3_2_0_72 (root cause RC120, finding W79). `Tool_mei2hum::parseStaff` placed a layer at the spine its number
names, and made a spine for every number up to the largest. A staff whose layers are numbered with a gap (its one layer
its 2, a file's second voice, as the app's two-staff scales are written) got a spine of null tokens only, with no time,
and a reader timed the staff by nothing: the music came back a beat late and five times as long (Alle Jahre Wieder:
quarters 0 to 32 read back as 1 to 152). Each layer number the staff has no layer of is now filled with a rest not seen
(`ryy`), the length of the staff, after the short layers are filled to it (patch 96). The converter's own note, "need to
add invisible rests in un-specified layers", was a warning only and is gone. (The mensural twin fills no layer at all
and is left as it is.)

Both, measured by MuseNote's export gate over every song, the Humdrum export read back by the engine, against tb.46:
songs whose notes or times differ 238 to 60, how loud 328 to 154, channel 339 to 165; no song worse in any aspect; 178
better. Parity: 0 of 22,940 outputs differ (no reader or drawing changes); seeded ids 3,215 of 3,215; every input reads
back from its MEI.

**Cases**: `test/native/test_tb47_humdrum_layers_ties_engine.cpp`:
- a staff whose one layer is its 2, the same under a staff of layer 1 (a two-staff scale), and layers 1 and 3: every
  spine timed, the Humdrum read back playing as the MEI;
- a tie from a note a slur ends on, and to one a slur starts on: one start, one end, played as the MEI;
- must not change: a tie's middle (`[`, `_`, `]`), and a staff of layers 1 and 2 (no rest added).
The first two fail on tb.46. Each part broken and caught: no fill, the rest always in the first spine, a tie's start or
end taking any link.

**Upstream status**: not offered.

### 99. A coda or segno sign's name written beside it is its name (tb.46)

Found by MuseNote plan V3_2_0_54's export gate (finding W76); fixed by plan V3_2_0_70 (root cause RC117). The MusicXML
reader reads a jump or a target from its words alone (patch 66). A file that writes a coda sign and its name "coda"
beside it, each in a direction of its own with no `<sound>` (Livin' La Vida Loca bar 68), was read as two targets in
one bar: the sign (`repeatMark`) and the words (`dir type="coda"`). The ABC export wrote `!coda!!coda!` on one note.
And since the order of play keeps one target label per measure, a name with a numeral ("Coda II") labelled the
measure's target only when the words were read before the sign.

Words that name a coda or segno whose sign the measure holds (in a direction of its own, with no words) are now that
sign's name: printed as written, untyped. The sign is the one target, labelled by its name (`codaii`), in the MEI and
in the order of play (`MeasureHoldsSign`, `NameOfSign`).

Parity, against tb.45: 32 of 22,940 outputs differ, all of 8 MuseNote songs (6 live): in each, the name's `dir` loses
its `type`, and its page the class with it. No element is added or removed (no id moves); no timemap, MIDI or pitch map
changes. Seeded ids 3,215 of 3,215; every input reads back from its MEI.

**Cases**: `test/native/test_tb46_sign_names_engine.cpp`: a coda or segno sign and its name, the name written after
or before it, at its beat or offset (one target, the words printed); "Coda II" beside a sign written first (the mark
labelled, and "To Coda II" after "D.C. al Coda II" lands there); five shapes that must not change (a name alone, a sign
alone, a sign and its name in one direction, a To Coda's sign, a segno in a To Coda II's bar, unlabelled). The first
two fail on tb.45. Each part broken and caught: the words still a target, the order of play or the mark unlabelled, a
sign with words counted as a sign, any jump's label taken for the name.

**Upstream status**: not offered.

### 98. A forward is time in its voice wherever it stands (tb.45)

Found by MuseNote's finding W35 and traced by plan V3_2_0_66 (root cause RC3); fixed by plan V3_2_0_68. The MusicXML
reader took a `<forward>` as cursor movement only. It made time when a later note needed the gap, or when the forward
was the bar's very last element (`!node.next_sibling()`), and then its whole length after what its voice held:

- a barline or a direction after it, a second forward, or a backup after it left the bar short (All Through the Night
  bars 62 and 63, two forwards in each voice: 2 beats of 4; Rock Around the Clock bar 42; Consider Yourself bar 17);
- a forward after a backup, over time its voice already had, was added again (Cabaret v2 bar 16: 5 beats of 4);
- a forward that filled its voice did not move the cursor, so its bar was marked not full (`metcon="false"`).

A forward with no note, backup or forward after it in its bar now brings its voice (its `<voice>`, else the current
layer's) to the cursor, with space only where the voice holds nothing yet; any other forward moves the cursor alone.
The furthest a bar's forwards carry the cursor is the bar's time, as MusicXML gives it: a bar they carried past
everything it holds, and back, is filled to there in the forward's voice at its end. A first version that filled at
every forward broke Chaka Khan v2 bar 20, where a forward of no voice takes the cursor to a chord symbol and is backed
up from; it was dropped.

Parity, against tb.44: 503 of 22,919 outputs differ. 38 ended songs of the MuseNote corpus, never served, play their
forwards (the files that cross their bars' ends, corrected since as new songs); the 35 songs MuseNote corrected in plan
V3_2_0_67 are new outputs. Of the live songs, 12: four play as their files give (the bars above); two play the padded
pickup their files write (America the Beautiful v2, Birdland: MuseNote finding W101, the files corrected); three fill a
voice to their bar's end, play identical (El día que me quieras v2, New York State of Mind v2, La Brabançonne's last
bar); four are marked full or not full by their true time (Fantomas, High Noon, Since I Fell for You v2; Superstar bar 1,
overfull by a sixtieth of a quarter). Seeded ids on a fresh thread: 3,212 of 3,212; every input reads back from its MEI.

**Cases**: `test/native/test_tb45_forwards_engine.cpp`: a forward before a barline or a direction, in a voice or of
none; forwards in a row; a forward after a backup; a forward then a backup with nothing after (the bar four beats; of
voice 2, its time in voice 2's layer); and two shapes that must not change (a forward to a chord symbol, backed up
from; forwards before their voice's notes). Four fail on tb.44. Each part broken and caught: the old "anything after it"
test, filling the forward's whole length, no fill at the bar's end, that fill always in the current layer.

**Upstream status**: not offered.

### 97. A bar is full by its longest voice (tb.44)

Found by MuseNote plan V3_2_0_66's export gate (root cause RC116). The MusicXML reader marked a bar not full
(`metcon="false"`) by where its cursor stood at the bar's end, which is where the voice written last ends; the bar's
longest voice was computed a few lines later, for its right barline. A bar whose voice written last ends early (All I
Ask of You's MusicXML export: voice 2, a half rest, written after voice 1's full bar) was marked not full. The bar's
time, its longest voice's, is now taken first and decides it.

Parity, against patch 95 alone: 69 of 22,674 outputs differ, the MEI of 23 songs and their locator MEIs, by
`metcon` only: 23 bars lose `metcon="false"` (full by their longest voice), 14 gain it (a voice runs past the meter
while the cursor ended on it: an overfull bar). No page, MIDI, timemap or pitch map changes, and no note moves.

**Cases**: `test/native/test_tb44_voice_layers_engine.cpp`: a whole note, a backup, and a half rest of voice 2 written
last make a full bar; a bar of one half note in 4/4 is still not full. The first fails on tb.43; the break (the cursor
again) caught.

**Upstream status**: not offered.

### 96. A staff is as long as its longest layer, each layer filled to it, in the Humdrum export (tb.44)

Found by MuseNote plan V3_2_0_66's export gate (root cause RC115). `Tool_mei2hum::parseStaff` (and its mensural twin)
took a staff's length from its first layer: a staff whose first-written layer is the shorter ended early, and the next
measure overwrote its last beats (`.ZZZ` tokens, rests of negative length). The MusicXML reader makes a bar's layers in
the order its voices first appear, so a bar that starts with voice 2 lists layer 2 first: In Your Own Sweet Way's
Humdrum export, garbled from bar 21. A staff is now as long as its longest layer, and each layer shorter than it is
filled to its end with a rest that is not seen (`ryy`): the staff's length alone was not enough, since a layer left
short ran its spine out of step with the others (I Just Can't Wait to Be King: two layers of two beats beside one of
four, then a bar of two; their spines merged before the barline). The measure's filling of a short staff, which
reached only its first spine, had hidden that where the first layer was the short one. (The mensural path writes every
length as 0 in the case tried, so it cannot show the fault there; it takes the staff's length by the same rule.)

No output of the parity set changes: the converter writes none of them. MuseNote's export gate (every song's Humdrum
export, read back by the engine), against tb.43: Goldfinger and its v2, English Country Garden and How to Save a Life
now play as their songs; no song plays worse. (The gate's census of element kinds counts more unseen rests.)

**Cases**: `test/native/test_mei_to_humdrum_engine.cpp`: a staff whose first layer, layer 2 or layer 1, is the
shorter converts with no `ZZZ` and no length below 0, and plays as written when read back; and two short layers
beside a full one, then a bar of two, play as written read back. The first fails on tb.43, the last with the staff's
length alone: both breaks caught.

**Upstream status**: not offered.

### 95. A note goes into its own voice's layer (tb.44)

Found by MuseNote plan V3_2_0_66, reading the bars of its census of bar times (root cause RC112; finding W73). The
MusicXML reader took a note's layer from its `<voice>` and `<staff>` only at a bar's start and after a `<backup>`
(`SelectLayer`, `m_isLayerInitialized`); any other note went into the layer of the note before it. A voice that begins
or resumes where the cursor already is needs no backup in MusicXML: Big Girls Don't Cry writes voice 1's last rest
right after voice 2's notes, both at the third beat's end, and the engine put the rest into voice 2's layer, which then
held five quarters in a bar of four (the bar played five). A node of another voice than the current layer's now goes
to that voice's layer: on its own staff, or, where the voice has none there yet but one on another staff of the bar,
that one (the note drawn cross-staff, as its voice's other notes there are). A node of the current voice, or one that
names none, stays in the current layer, as before: a note of the voice on another staff is drawn there, cross-staff
(placing every voiced node by its staff, as the patch first did, took cross-staff notes off their voice: an MEI's
cross-staff notes exported to MusicXML and read back, 16 of 18 lost).

Parity: 55 of 22,674 outputs differ, all of the 9 songs that write a voice change with no backup (20 bars): each
keeps its notes and pitches, its voices now in their own layers. Six play their bars at the file's length again (Big
Girls Don't Cry 303 quarters, now 300; How to Save a Life 518, now 508; Your Song and its v2 5 21/32 fewer; Paper Planes;
Chaka Khan), three only change layers (In Your Own Sweet Way, All I Ask of You, The Winner Takes It All). Chaka Khan's
MIDI has 3 note-ons fewer: unisons of its two voices now struck at one time on one channel, every note in the
timemap as before. The annotation locator: 64 notes (74 by source ids) moved from another voice's layer to their own,
and 629 generated ids renumber after them; MuseNote's resolver places 2,472 of 2,517 marks of the 3.2.0 kind on their
notes, 32 not at all, 13 on a note of the same pitch and length in the same bar. Seeded ids 3,177 of 3,177; read back
from MEI 3,571 of 3,571.

**Cases**: `test/native/test_tb44_voice_layers_engine.cpp` in MuseNote's `corelib/verovio`, three: two voices written
with a voice change and no backup read the same layers, notes and MIDI as the same voices written one after the other
with a backup, on one staff and on two, each layer two half notes; a note of the current voice on another staff stays
in its layer with its staff; a note of another voice on a staff its voice has no layer on joins the voice's layer,
drawn there, the same as written voice by voice. The first and third fail on tb.43; three breaks caught (tb.43's early
return; every voiced node placed by its staff; no layer of the voice on another staff looked for).

**Upstream status**: not offered.

### 94. A multi-bar rest's own barlines and chord symbols are read with it (tb.43)

Found by MuseNote plan V3_2_0_29's export round trip (root causes RC110 and RC111; findings W43, W95, W96). Two faults
of the MusicXML reader's handling of a multi-bar rest, which is one MEI measure for all its bars:

- On the bar the rest begins in, the reader built the rest at the `<attributes>` that hold its `<multiple-rest>`,
  read what followed them for directions and sounds alone (`ReadMultiRestMarks`) and stopped reading the bar.
  MusicXML lets a bar hold its elements in any order: a barline written after those attributes was lost (a repeat
  start, an ending, a one-bar rest's right barline: MuseNote's own export, writing the attributes first, played Afro
  Blue's last repeat from the top), and a chord symbol (Afro Blue writes Fm7 and F♯7 there, over three rests).
- The rest's last bar's barlines were read after the rest's measure was placed in the order of play (`AddMeasure`):
  what they say of the order, a repeat end or an ending's stop, was left pending and applied to the bar after the
  rest. A score whose rest ends a repeat repeated the bar after it.

`ReadMultiRestMarks` now reads the rest's first and last bars' barlines, wherever the bar writes them, and its first
bar's chord symbols (where they would stand before the rest's attributes), before the rest's measure is placed; the
read after it in `ReadMusicXmlPart` is gone. A chord symbol of a later bar has no place in the rest's one measure: it
is left out with a warning.

Parity: 4 of 22,674 outputs differ, all of Afro Blue, the corpus's only file with a chord symbol after a rest's
attributes: its MEI, its page and its two locator MEIs gain Fm7 at bar 50 and F♯7 at bars 66 and 70, and the generated
ids after them renumber; its MIDI, timemap and pitch map are unchanged. No file of the corpus writes a barline after a
rest's attributes. Afro Blue's rest that ends ending 1 with a repeat (bar 32) is now placed with the rest; it played
right before, because bar 33's own ending took the pending stop over, and its sections are the same. 19 other songs
end a rest's last bar with a barline of style alone, set on the measure at once either way. Seeded ids 3,177 of 3,177;
read back from MEI 3,571 of 3,571.

**Cases**: `test/native/test_tb43_rest_marks_engine.cpp` in MuseNote's `corelib/verovio`: one score written two ways
(the rests' barlines and chord symbol before their attributes, and after) reads the same MEI but for its generated ids
and the same MIDI: the two-bar rest's measure with its repeat start and end and the chord symbol, the one-bar rest's
measure with its double barline, the rest repeated (the last note at quarter 24; on tb.42, 20 written one way, 32 the
other); a chord symbol in a rest's second bar is left out and the log says so. Both fail on tb.42; four breaks caught
(no barline read there, the last bar's read after the measure is placed, no chord symbol read, a later bar's read).

**Upstream status**: not offered.

### 93. A chord's beam is read once (tb.42)

Found by MuseNote plan V3_2_0_28's export round trip (root cause RC109; finding W39). The MusicXML reader read a
beam's begin and end from every note of a chord, where the marks are the chord's. Written on each of its notes
(Notation Composer does; MusicXML allows it), a begin read while the chord was open started a beam inside the chord
(`ReadMusicXmlBeamStart` refuses a second beam only when a beam is on top), the chord's next note found no chord on
top to join ("Chord starting point has not been found") and the bar's later notes were lost with it, and an end with
nothing left open went to `CloseBeamSpan`: Love Is Strange kept one note of 21 in each of four bars, the bar marked
not full, with beam spans pointing at notes it dropped. A break in the second beam was set on every note of the chord
besides the chord. A chord's marks are now read once, at its first note, from the first of its notes that carries any
(`BeamMarksOf`): the begin the beam is built from, the begin a tremolo counts its beams by, the end and its break. A
later note of a chord reads none. Where a beam and a tuplet start on one note, their nesting still compares the marks
where the file writes them, as it does the tuplet's stop.

Parity: 7 of 22,674 outputs differ, all of Love Is Strange, the corpus's only file that writes a chord's marks on more
than its first note (20 chords; 1,953 beamed chords carry them on the first note only): its page, MIDI, timemap, pitch
map, MEI and its two locator MEIs. Its four bars read their 7 chords and 21 notes each, full (342 notes in all, now
422; 338 played, now 418); 8 beam spans fewer (82, now 74), and the generated ids after bar 2 renumbered. The spans
left are the file's: 77 first beams it never ends in their bar, and 31 ends of the first beam while it marks a higher
one "continue", read as a break of the second beam (a fault of the file, which no reading of a correctly marked file
reaches). Seeded ids 3,177 of 3,177; read back from MEI 3,571 of 3,571; locator 0 failures.

**Cases**: `test/native/test_tb42_chord_beams_engine.cpp` in MuseNote's `corelib/verovio`: a bar of beamed chords and
a bar whose second beam breaks, each with the marks on every note, on the first only and on the second only: every
note read, in its beams, the bar full, no beam span, the break on the chord alone. Both fail on tb.41; four breaks
caught (a later note reading its marks again, the marks read from the first note only, the end read from each note,
the begin read from each note).

**Upstream status**: not offered.

### 92. Every movement plays its own order of play (tb.41)

Found by MuseNote plan V3_2_0_62's device check (root cause RC107; finding W94). `Doc::ExpandExpansions` generated an
`<expansion>` for every `<score>`, then followed the first it found in the document: a document of several movements,
an ABC tune book among them, played the others as written, their repeats and jumps left out (two tunes, each repeated,
every movement asked for: 64 notes played of 82). Each score's own order is followed, the first `<expansion>` in it;
their costs are counted together against patch 84's bound (the document as played). An order named (`expand`) is
followed alone, as before.

No output of the parity set changes (22,674 outputs, 0 differ): every score of it holds one movement.

**Cases**: `test/native/test_tb40_mei_reads_back_engine.cpp`: two tunes, each repeated, play 16 notes from the file and
from its MEI, every movement asked for; the break (the first score's order alone) caught.

**Upstream status**: not offered.

### 91. Nested slurs are laid out in the document's order (tb.40)

Found by MuseNote plan V3_2_0_62's round-trip gate (root cause RC106; finding W93). `AdjustSlursFunctor` adjusted
each outer slur to its inner slurs walking a `std::map` keyed by the slurs' positioner pointers: in the order of their
memory addresses. Where slurs nest, the order decides where they go, so a score was laid out otherwise from one load to
another: Imagine (Humdrum), its MEI loaded while the file's toolkit was alive, put line 2 71 units lower than the
file's own page. The outer slurs are taken in their positioners' order, the document's.

No output of the parity set changes by it: a dump's fresh process gives the positioners rising addresses, the order
they are made in.

**Cases**: `test/native/test_tb40_mei_reads_back_engine.cpp` in MuseNote's `corelib/verovio`: Imagine laid out with the
engine's objects given rising, then falling addresses from an arena of the test's own; the break caught.

**Upstream status**: not offered.

### 90. A number is written so that it reads back as itself (tb.40)

Found by MuseNote plan V3_2_0_62 (root cause RC104; the audit's W32). `Att::DblToStr` and `Att::MeasurebeatToStr`
wrote every number rounded to four decimals, through a stream of six significant digits: a beat of 1.21875 was written
"1.2188" and read back as another beat (138 corpus songs carry beats written to four decimals; in 5 a line drawn from
the MEI moved by a unit). Each number is written as the shortest decimal that reads back the same (15 significant
digits, else 16, else 17), in the classic locale and in plain form.

Parity: the MEI of 421 outputs changes, 1,363 lines, numbers only (a beat of 2 and 11/12 is "2.9166666666666665"
where it was "2.9167"). No SVG, timemap, MIDI or pitch map changes by it.

**Upstream status**: not offered.

### 89. The MusicXML reader holds a text as MEI holds it (tb.40)

Found by MuseNote plan V3_2_0_62 (root cause RC103; the audit's W32, "a text read back from MEI is divided into runs
otherwise"). The reader held texts in forms MEI cannot hold, so the same score read back from its MEI was drawn
otherwise: texts side by side (a tempo's "(", " = ", its number and ")"), an empty text (an empty lyric), and white
space with a line break at a text's ends (a lyric "nel" and a newline), which the MEI reader takes as the file's
layout. At the end of the import the texts of every element are joined where they stand side by side, an empty one is
removed, and the white space with a line break at the start of the first or the end of the last is taken off. That
rule, the MEI reader's, is one pair of functions now (`LeftTrimLaidOut`, `RightTrimLaidOut` in `vrv.cpp`), used by
both readers.

Parity: the page of 282 scores (183 by their tempo marks, 98 by an empty lyric, 1 by both), their runs and boxes, no
mark moved; 4 more where a lyric ended in a line break, their bars as wide as their notes need; the MEI of 7 songs
(21 outputs), the line break gone from a lyric. No timemap, MIDI or pitch map changes.

**Upstream status**: not offered.

### 88. A document holds each id once (tb.40)

Found by MuseNote plan V3_2_0_62 (root cause RC102; the audit's W32). Ids came from one counter per thread, which a
seed sets back, and nothing kept a document from being given an id it already held:
- a load under the seed its file's ids were made with (MuseNote's reader loads its own MEI with `xmlIdSeed` 1) gave
  the objects it makes without an id (texts, stems, measure numbers, lines, pages) ids the file gives to other
  elements. Of the 3,157 corpus songs, 3,138 MEI views held ids twice on their pages, a note's among them in 2,964:
  the app gave such a note another element's box, and a tie, a connector or an ending's bracket was drawn into another
  element's group;
- another document's seeded load on the thread (a thumbnail, an import, a print) did the same to a document's later
  layouts, and a thread that had built nothing reseeded at random on its first object.

`MEIInput::Import` reads its file's ids first and moves the counter past those of the generated form
(`Object::ContinuePastIDs`: each read back to its place in the sequence with the hash's inverse, the counter to the
start of the widest stretch none is in). Each document keeps its own place in the sequence (`DocIDScope`, swapped in by
the outermost of a load, a re-layout, the drawing of a page, the document for playback, the export and an edit;
`Object::ContinueIDs` marks the thread seeded). The ids a file gives are kept.

Parity: the ids of 20 MEI inputs' own objects on their pages (nothing else on them), and of the order of play the MEI
of 20 Humdrum scores writes (patch 75's copy, now on the document's own place). Annotation locator: 0 failures (a
million notes). Seeded ids on a fresh thread: 3,177 of 3,177.

**Cases**: `test/native/test_tb40_mei_reads_back_engine.cpp`: a score's MEI loaded again with the seed holds each id
once and keeps its notes' ids; a re-layout after another toolkit's seeded load holds each id once; a re-layout on
another thread gives the loading thread's ids; two seeded loads of one MEI give the same ids. Three breaks caught.
The parity gate gains `roundtrip/status` (MuseNote's `tool/parity/roundtrip.cpp`): every input read back from its MEI
as it was, each id once on every page, after another toolkit's seeded load too: 3,571 of 3,571.

**Upstream status**: not offered.

### 87. An order of play given among other orders is followed (tb.39)

Found by MuseNote plan V3_2_0_61 (root cause RC98; the audit's finding
W31). A score may give more than one order of play: an MEI `<choice>` of
expansions, or Humdrum's `*>[A,A,B]` beside `*>norep[A,B]`, which the
Humdrum reader holds as `<choice><orig>` (the main list, whichever the
file gives first) `<reg>` (the others). `ExpansionMap::Expand` looked for
the parts an order names under the order's own parent, the `<orig>`; the
parts stand beside the `<choice>`, none was found, and the score played
its bars once (MuseNote worked round it by loading every Humdrum score
twice more, from a copy with its other orders blanked: RC99). The order's
scope is now its parent or, where that is an editorial element that holds
none of the parts the order names, the nearest ancestor that does. An
order inside a reading that holds its own parts keeps the reading. The
order played is still the one the engine shows (the first visible: the
`<orig>`).

No output of the parity set changes (22,674 outputs, 0 differ; seeded ids
on a fresh thread 3,177 of 3,177): no corpus file gives two orders. One
plain load plays what a load with `expandAlways` plays, timemap and MIDI
byte for byte, for the 299 Humdrum inputs at hand.

**Cases**: `test/native/test_tb39_order_among_orders_engine.cpp` in
MuseNote's `corelib/verovio` (3 cases); the rule broken on purpose, the two
cases with two orders fail.

**Upstream status**: not offered.

### 86. The document for playback reads the score as loaded (tb.38)

Found by MuseNote plan V3_2_0_59 (root cause RC94), measuring the order of
play. Since patch 75 the engine's MEI holds the order a score is played in,
where no reader wrote one (`WithOrderOfPlay`), and that order is written on
a copy, on ids from the thread's counter, which is set back after. The
document for playback (`Toolkit::SetMidiDoc`) read that MEI straight after,
and gave its own new objects (the accidentals it makes of `@accid.ges`) the
same ids: an order's sections and the order itself shared their ids with
accidentals. Nothing was played wrong, the sections standing first, but a
document holds each id once, and patch 84's lookup of what an order names
walks the document for an id held twice. The document for playback reads
the score as loaded (a private `GetMEI` with the order left out) and works
the order out itself, by the same rule, as it did before patch 75.
`ExpansionMap::FindWritten` says it once for an id an order names that two
elements hold.

**Upstream status**: not offered (patch 75 is ours).

### 85. The verses of a layer in one walk (tb.38)

Found by MuseNote plan V3_2_0_59 (root cause RC92; the audit's finding W7).
`Doc::PrepareData` resolved the lyric connectors with a walk of the whole
document for every staff, layer and verse, and `Page::AdjustSylSpacingByVerse`
spaced the syllables with a walk of the page for each verse: a Humdrum
`**vvdata` token of 3,000 words (a verse for each word) took 17 seconds by
the square of its words, and patch 31 (tb.14) kept a token of more than 64
words as one verse to stay clear of it, otherwise than the format says.

- `PrepareLyricsFunctor` walks each staff and layer once and follows each
  of its verses on its own (the current syllable of each verse number): the
  notes it tracks are the same for every verse of a layer, and a syllable in
  no verse is followed in each, as each walk met it.
- `RecordSylSpacingFunctor` records in one walk of the page what the walk of
  each verse met (the systems and the ends of the measures, the staves of
  its number, its verses), and each verse is spaced in turn from its record,
  as before: the verses still move the measures one after the other.
- Every `**vvdata` token is split into its words (`kMaxVvdataVerses` goes).

3,000 words now take 0.1 s, 10,000 0.4 s (never came back on tb.13).

**Upstream status**: not offered; `develop` of 2026-10-08 walks each verse.

### 84. An order of play is followed as far as the score as played can be held, and a score that cannot be played is not played (tb.38)

Found by MuseNote plan V3_2_0_59 (root causes RC91 and RC93; the audit's
findings W6 and W7).

- **One document for playback, or none (RC91).** Where the engine could not
  follow a score it played the score as written, every repeat and jump
  dropped: the MIDI document could not be read back from the score's own
  MEI (patch 7), or its order was past the bound (patch 16). The warning
  that said so was erased by the caller's next `ResetLogBuffer`. Such a
  score is now drawn and not played at all: `SetMidiDoc` returns false and
  keeps the reason, every caller resets its log first and returns what it
  returns for nothing (`RenderToMIDI` and `RenderToTimemap` an empty string,
  `RenderToTimemapFile` false and no file, the pitch, time and expansion
  lookups empty), and logs the reason ("The score cannot be played: ...").
  `Doc::ExpandExpansions` marks an order past the bound as refused
  (`ExpansionMap::IsRefused`).
- **The copies of an element share one list (RC93).** `ExpansionMap` kept,
  under every copy's id, its own list of all the copies, and every list was
  written to at each copy: k copies cost k times k. One note repeated 2,000
  times peaked at 839 MB, 16 notes at 5 GB. Each id now names its group
  (`m_groupOf`, `m_groups`): the same lists, in the same order, written once;
  the engine reads `FirstOf`, `LastOf` and `CountOf`, and the toolkit's two
  calls copy a list. 2,000 times one note: 45 MB.
- **The parts an order names are found where they stand (RC93).** `Expand`
  looked each one up in the whole document (`FindDescendantByID`), which
  grows with every copy, and searched the parts played so far as a list:
  200 repeat ends in a row took 21 seconds. The objects of the document are
  recorded by their ids before it is expanded (`RecordWrittenIds`, every one
  and those a walk of what is shown meets), with every object `Expand` makes
  (`RecordMade`); a part is found where it stands under the expansion's
  parent, and an id held twice or under something hidden is looked for as
  before. The parts played are a set. The place of a new container is found
  by `prevSect`'s ancestors (`GetDirectChild` searched the whole parent
  first: 2 to the 14th plays took 13 seconds, now 2.5).
- **The bound is the elements the score holds as played (RC93).** The cost
  was each section by the times it is played, squared, against 1,000,000;
  past it the order was dropped. It is each section's elements by the times
  it is played, against `OrderOfPlay::s_maxCost` = 100,000: the dearest of
  MuseNote's 3,571 scores and inputs holds 7,819 (Piano Man); 100,000 take
  some 350 MB and 2.5 seconds on a desktop. The writers of an order stop at
  one element a reference, past the bound (`OrderOfPlay::Add`, and the MEI
  to Humdrum converter's own count). A repeat is played as often as it says:
  the clamps at 100 go (a MusicXML `times`, an ABC repeat's colons, an ABC
  `P:` count, the order rule), and the ABC `P:` field is read until it names
  more than the bound, not cut at 2,000 letters.

**Upstream status**: not offered; `develop` of 2026-10-08 keeps a list for
every copy and plays a document it cannot read back without its order.

**Gates of tb.38** (patches 84 to 86): the native suite, 368 cases with
asserts in Release and under the address sanitizer with libc++ hardening;
the new cases fail on tb.37 (6 of 8; the other two guard what stays as it
was, and their breaks are caught), and 12 deliberate breaks, each caught:
the refusal, the vvdata split, the MusicXML and the two ABC counts, the
read of the score as loaded, a syllable in its own verse, the walk of the
verses (reading and spacing), the copies' lists, the lookup of a part, the
place of a container, and the linear count.
Parity tb.37 to tb.38: 22,674 outputs over 3,177 scores and inputs, 0 differ (no
score of the corpus reaches a limit these patches change); seeded ids on a fresh
thread, 3,177 of 3,177. MuseSync's 24 starters give the same timemap and MIDI.

### 83. The pieces of a jump written apart in its bar are its print (tb.37)

Found by MuseNote plan V3_2_0_56 (root cause RC80), tracing the songs the guards
refused. "D.S. § al Coda ⊕" is often written as several directions in one bar:
the words "D.S.", a segno sign, the words "al Coda", a coda sign. A sign with no
sound of its own there was read as a target (a segno in the D.S.'s own bar; a coda
the To Coda jumps to inside the bar it returns from), and the words "al Coda" alone
as a To Coda (patch 80, which reads "Al Coda" as the To Coda some editions write).
A D.S. never lands in its own bar, nor a To Coda in the bar of the jump back. In a
bar that holds a D.C. or D.S. (by its sound or its words), a segno or coda sign
with no sound of its own and the words "al Coda" alone are now that jump's print
(`MeasureHoldsJumpBack`, `IsTailOfJump`): drawn, and no mark of the order. "Al
Coda" in a bar with no jump back is a To Coda, as in patch 80.

### 82. A Fine that names its times ends the play in that pass (tb.37)

Found by MuseNote plan V3_2_0_56 (root cause RC79). MusicXML gives any sound
particular times through a repeat (`time-only`), and a Fine with them ends the
play in that pass. The reader kept a Fine as a bare flag, and the order ended the
play at a Fine only after a jump back: a Fine meant for the last time through a
repeat, in a song with no D.C. or D.S., could not be said in a file at all. The
reader keeps a Fine's times (a type token of its MEI, as a jump's), and the order
ends the play after the Fine's part in a pass it names. A Fine with none ends it
after a jump back, as before.

### 81. Jump words that say more: "with repeat" plays the repeats again, "2nd time to Coda" is for that pass (tb.37)

Found by MuseNote plan V3_2_0_56 (root cause RC75, its second part). Words a jump
is written in can say what MusicXML says with `after-jump` and `time-only`. "With
repeat", "(w. repeat)", "play repeat" after a D.C. or D.S.: the repeats are played
again after the jump (`JumpInfo::m_playRepeats`, the type token "repeats" in the
MEI, read back by the order rule). "2nd time to Coda", "at 5th verse go to Coda":
a To Coda for the pass its words name (the times token, as a sound's
`time-only`). The reader passes the times and the repeats of words on as a sound's
(`PlayJumpOfWords`). A wording that names what the order cannot hold (a lyric
verse, "Repeat C for solos") is not guessed at.

### 80. Jump words of other spellings and languages, and a jump with an instruction that is no part of the order (tb.37)

Found by MuseNote plan V3_2_0_56 (root cause RC75). `JumpOfWords` (patch 66) read
whole phrases of MuseScore's vocabulary. It now also reads a comma for a dot
("D,S,al.fine"), a phrase in brackets ("(fine)", "(Per la coda)"), "al" written
"a" or with a dot ("D.S. a Coda", "D.C.al.Coda"), a To Coda in other languages
and editions ("Zur Coda", "Per la coda", "Al Coda"), and a D.C. or D.S. followed
by an instruction with no part in the order ("D.S. and fade", "to fade", "vamp
and fade on E", "D.C. (to Verse 2)"): that jump. Each is a whole phrase of a stated
form.

### 79. A D.C. or D.S. in an ending is taken the last time the ending is played (tb.37)

Found by MuseNote plan V3_2_0_56 (root cause RC74). A D.C. or D.S. in an ending
that names no times was dropped: only the jump of the endings' last part was read,
after all of them, and the play went back to the repeat's start as if the endings
were a repeat (Pistol Packin' Mama: a D.S. in its first ending went to bar 1, not
the segno). It is taken the last time the ending is played. Where the ending has
no repeat sign of its own it is the ending's way back; where it has one, the
repeat comes first, then the jump (MuseScore's practice, the owner's choice; a
file that names its times is followed).

Cases (patches 79 to 83): `test_tb37_refused_songs_engine.cpp` (8 cases): a D.C.
or D.S. in an ending with no repeat sign (Pistol Packin' Mama's and Joshua Fit The
Battle Of Jericho's shapes) and in an ending for two passes; a D.C. at a repeat's
end after the repeat; jump words of other spellings and languages; a jump followed
by an instruction, and what is no jump left as words; "with repeat" (and the score
read back from its MEI); a To Coda for the pass its words name (and read back); a
Fine that names its pass (and read back); the pieces of a jump written apart in its
bar (Hero's, Nellie the Elephant's, Every Little Thing She Does Is Magic's and
Ironic's shapes, the marks of the MEI counted). One case of
`test_tb31_jumps_in_words_engine.cpp` turns round ("D.S. and fade" is that D.S.).
Each new case failing on tb.36. Breaks, each caught (13): the jump in an ending
not taken; taken before its last pass; a comma not read as a dot; brackets kept;
the To Coda of other languages not read; the instruction after a jump not read;
"with repeat" not read; a pass to coda not read; the MEI's "repeats" not read back;
a Fine's times not kept; the play not ended at a timed Fine; a sign beside a jump
back read as a target; "al Coda" beside a jump back read as a To Coda. Native suite
360 of 360; with asserts and the address sanitizer the same; the engine with
asserts over every live song and the cases (2,771 of 2,771). Log-format audit: 0
calls. Parity tb.36 to tb.37: of 22,191 outputs, 264 differ, in 48 songs, each a
song whose jump words or jump in an ending these patches read. 25 play otherwise,
each judged by MuseNote's song guards: 16 they refused on tb.36 pass, 4 they now
refuse lacked in their files a target the words ask for (corrected in MuseNote's
song list, or kept by the owner as they play), the others they refused before as
after. The MEI and page of the 23 more change (words typed, signs print). 45 keep
every note id; in 3 (Hero, Ironic, Every Little Thing She Does Is Magic) generated
ids move where a sign becomes print, every note in its place (the annotation
locator: 0 failures, 479,936 of 480,161 generated ids kept). Seeded ids 3,108 of
3,108. MuseSync's songs: every note the same, all 33. MuseNote's guards:
`bar_times.py` passes (finding W73 as before, 44 songs), `endings_whole.py` names
the same 10 files. MuseNote's export gate over list 9, with its export of a jump
"with repeat" (MuseNote RC81): no song worse in any format (MusicXML 2,756; ABC by
abc2midi 2,338, six named apart; ABC by the engine 2,610; Humdrum 218, finding W79
as before). The song guards over list 9 refuse 152 songs, against 164 on tb.36.

**Upstream status**: not offered (patches 79 to 83).

### 78. A document read back from its own MEI keeps the work its music is of (tb.36)

Found by MuseNote plan V3_2_0_55 (root cause RC73), in parity of patch 75. The
MEI writer writes the work the music is of as `<music decls>` (`Doc::m_musicDecls`,
set by the Humdrum reader), and the MEI reader did not read it: a document read
back from its own MEI lost it (patch 75's copy of 20 Humdrum test files; the MIDI
document; MuseNote's transposition, which reloads the score's MEI). The reader
now reads it.

### 77. A To Coda written as a coda of type "toCoda" is a To Coda (tb.36)

Found by MuseNote plan V3_2_0_55 (root cause RC72, finding W80). MEI has no
`repeatMark` function for a To Coda. MuseNote's editor writes one as a coda
refined by its type (`func="coda" type="toCoda"`), and MuseNote's exports read
it so; the order rule (`MarksOf`, every format) read every coda `repeatMark` as a
coda sign, and knew a To Coda only as the MusicXML reader writes it (`<dir
type="tocoda">`). A D.S. al Coda made in MuseNote never went to its coda (the
editor's segno, To Coda, D.S. al Coda and coda played 1 2 3 4 2 3 4 5). A coda
`repeatMark` whose type's first token is "toCoda" (any case) is now a To Coda
jump, with its label and its times; one with no such type is a sign as before.

### 76. The parts of an ending a sign or a repeat divides keep their order through Humdrum (tb.36)

Found by MuseNote plan V3_2_0_55 (root cause RC70). Since tb.35 (patch 74) such
an ending holds its parts as sections, and the order names the parts. The MEI to
Humdrum converter labelled only the parts standing directly in the score's
section, and wrote no order at all when the list named anything else: the
export of such a score was played once through read back. The converter now
labels each part the order names: the first with the ending's label, each other
with it, its place in small letters and the ending's number again (`*>A2b2` after
`*>A2`), so that the label ends in the number and starts with the section's
letters. The Humdrum reader reads such a label, of the ending's number, as a
part of that ending: a section inside it, the ending's bars before it its first
part (the ending's own id is then its label's with "-ending"). Read back, the
ending holds the same bars in the same parts and plays the same order. A reader
that follows only the list (humlib's `thru`) plays the labels as the order says.

### 75. A score with no order of its own is given out with the one it is played in (tb.36)

Found by MuseNote plan V3_2_0_55 (root cause RC68, finding W50). Every export of
MuseNote's starts from the engine's MEI of the score (`getMEI`). For a score with
no `<expansion>` (made in an editor, an MEI file), the one rule (tb.21) worked
the order out only to play it, and the MEI given out held none: the Humdrum
converter, which writes an order only from an `<expansion>`, wrote a D.C. as its
words, and read back the score was played once through. `Toolkit::GetMEI` (a
whole score, score-based, no filter) and `Toolkit::ConvertMEIToHumdrum` now pass
a score with no order through a copy (`Toolkit::WithOrderOfPlay`): read with
`Doc::m_writeOrderOnly`, so that `ExpandExpansions` writes the one rule's
`<expansion>` where a score has none and plays nothing out, and written out
again. The loaded score, its drawing and its ids are untouched, and the thread's
id counter is set back after the copy (`Object::GetIDCounter`,
`SetIDCounter`). A score with an order of its own, or one whose order cannot be
worked out (more than one section at its top, editorial content), is given out
as it is.

Cases (patches 75 to 78): `test_tb36_order_written_engine.cpp`: a score made as
MuseNote's editor makes it with a D.C. al Fine, a D.S. al Coda (patch 77) and
endings beside loose bars, given out with its order and through Humdrum played as
the score; one with an order of its own given out with it (alone, and beside a
second score with none); the loaded score drawn with the same ids after it is
given out; a score whose order cannot be worked out given out as it is; an ending
divided by a coda sign (first and second ending) and by a repeat, through Humdrum
the same bars in the same parts and the same order; `<music decls>` kept, with an
order of its own and without. Three cases of `test_mei_to_humdrum_engine.cpp` turn
round (a score made in MuseNote, with endings or a D.C., is exported with its
order: MuseNote finding W50). Each new case failing on tb.35. Breaks, each caught
(13): getMEI giving no order; the converter given none; the id counter not set
back; an order written over one of its own; the copy played out; a To Coda read
as a coda; the list not naming a part; no part recorded; a part's label not
written; a part's label without the number; the reader keeping no part; the first
part not its own section; `@decls` not read. Native suite 352 of 352; with asserts
and the address sanitizer the same; the engine with asserts over every live song
and the cases (2,771 of 2,771). Log-format audit: 0 calls. Parity tb.35 to tb.36:
of 22,191 outputs, 20 differ, the MEI of the 20 Humdrum test files with repeats,
each given its order (one `<expansion>` and the sections it names), every other
line and every note id the same; the 105 others are the 15 songs published since
(list 10), new. Over every live song with its order taken out (2,765, as a score
made in an editor is), the MEI given out is tb.35's but for the order (1,633 are
given one), no element id moves, and every one plays the same. Seeded ids 3,108 of
3,108. MuseSync's songs: every note the same, all 33. MuseNote's export gate over
list 9: no song worse in any format (MusicXML 2,756; ABC by abc2midi 2,335, six
named apart: abc2midi plays four passes at most, MuseNote RC67; ABC by the engine
2,608; Humdrum, judged now, 218 songs that play otherwise, against 221 on tb.35,
listed as MuseNote finding W79).

**Upstream status**: not offered (patches 75 to 78).

### 74. An ending a sign divides stays whole, and a repeat inside an ending is played (tb.35)

Found by MuseNote plan V3_2_0_54 (root causes RC62 and RC65, finding W63). Where a
sign (segno, coda) or a repeat sign inside an ending starts a new part of the order
of play, the bars on one side were moved out of the ending: `WriteOrderOfPlayFor`
(ABC, MEI) put the first part in a section before the ending, and the MusicXML
reader began a plain section at the sign. The bracket stopped at the sign, and read
from MusicXML a first ending's bars after a sign were played in the second pass
too. The parts now stay in the ending as sections inside it (MEI 5 allows an
ending to hold sections): the reader gives a part begun inside an open ending, at
a sign or after a repeat sign, that ending's passes, and builds one ending element
for an ending's parts; `WriteOrderOfPlayFor` puts a part that does not fill its
ending in a section inside it; the expansion keeps an ending whose parts are
played, and places a copy after the ending the part before it stands in.
Building it found that the order had no repeat inside an ending (RC65): a part
beginning a repeat there took the ending's passes, its closing sign was read as
the ending's own, and the ending did not go on after it. A repeat begun and
closed inside an ending is now the ending's own, played its times in each pass
the ending is played; its sign does not send the play back for the next pass.

### 73. A decoration written before an ABC bar line is the bar line's (tb.35)

Found by MuseNote plan V3_2_0_54 (root cause RC61, finding W63). ABC 2.1, 4.14:
decorations may be applied to bar lines. The ABC reader kept only a jump written
after a bar's last event and before its bar line at the bar's end; any other
decoration (segno, coda, fermata...) waited for the next note, in the next bar.
Every decoration so written is now the bar's last event's, at the end of the bar
the line closes. Four's coda, read back from its ABC export, no longer divides its
second ending.

Cases (both patches): `test_tb35_ending_kept_whole_engine.cpp`: a coda sign inside
a second ending and a segno inside a first ending (the ending holds all its bars;
the first ending's bars after the sign played in its pass only; the score played
out puts a copy after the ending), a repeat inside an ending, closed at its end
and closed with the ending going on (each MusicXML score and its MEI twin alike),
and ABC: `!coda!|`, `!segno!|`, `!fermata!|` in the bar the line closes, one
before a note unchanged, Four's shape, a coda inside an ending. Each failing on
tb.34. Breaks, each caught (9): only jumps at the bar's end; a part begun in an
ending not the ending's; no one ending for its parts; the part after a repeat sign
in an ending not the ending's; ABC and MEI moving a part out of its ending; the
expansion removing an ending as unplayed; a copy put inside an ending; no repeat
inside an ending; an ending not going on after its own repeat. Native suite 346 of
346; with asserts and the address sanitizer 346 of 346; the engine with asserts
over every live song and the cases (2,771 of 2,771). Log-format audit: 0 calls.
Parity tb.34 to tb.35: 19 of 22,086 outputs differ, in 4 scores, each judged:
Everything, Livin' La Vida Loca and Till There Was You (files whose "2." starts on
the repeat sign's bar, now held as written; their files are corrected, MuseNote
RC63), and one ABC export (I Guess That's Why They Call It The Blues: a repeat
opened at its second ending, `::`, is played; its bars played 63 on tb.34 and 70
now, the song's 71). The annotation locator: 0 failures, every note id kept.
Seeded ids 3,093 of 3,093. MuseSync's songs: every note the same, all 33.

**Upstream status**: not offered (patches 73, 74).

### 72. A part played again plays under its own score definitions (tb.34)

Found by MuseNote plan V3_2_0_52 (root cause RC58, finding W61). The expansion
(`ExpansionMap::Expand`, every format) copies a section or an ending after the
bar the play comes from; a score definition written before the part, outside
it, or at the score's start, was not copied with it, so a part played again kept
the time signature (or key, clef, transposition) it arrived with: a whole-bar
rest written in 4/4 before an ending played two beats on its later passes (Those
Were the Days v2), a 3/4 first bar reached again from a 4/4 bar played four
(Caresse sur l'océan). Before expanding, the definitions in effect at the start
and the end of each part as written are recorded (the score's own first
definition included, with every scoreDef, staffDef and clef, key or time
signature in a layer); where the order places a part after another bar than the
one written before it, what of its own differs from what is in effect there is
said again just before it, in a score definition whose ids are the part's with
`-def` and `-def-N`. The played-out score shows the change where it happens.

### 71. A bar of empty space plays its meter (tb.34)

Found by MuseNote plan V3_2_0_52 (root cause RC57, finding W61). The engine
timed the whole-bar elements by the meter and left `mSpace` out, so a bar of
empty space (the MusicXML reader's form of a hidden whole-bar rest) was played
for no time (Green Onions, Fatback). MEI's events that completely fill a
measure are `mRest`, `mSpace` and their kin: an `mSpace` is timed and aligned
as an `mRest` (`layerelement.cpp`, `alignfunctor.cpp`).

### 70. A rest with no type is a whole-bar rest only where its ticks fill its bar (tb.34)

Found by MuseNote plan V3_2_0_52 (root cause RC56, finding W61). The MusicXML
reader read a rest with no `<type>` as a whole-bar rest even where its ticks did
not fill its bar; in a bar shorter than its meter the engine plays a whole-bar
rest for no time (What Makes You Beautiful, bar 38). Now it is a whole-bar rest
only where its ticks are its bar's by the meter (as `measure="yes"`); otherwise
a rest of the value its ticks make, or, where no value makes them, the longest
value under them in a tuplet that shows nothing for the ratio left. A hidden one
that does not fill its bar is a gap of its ticks.

### 69. A mark placed past its bar's end is placed where its time falls (tb.34)

Found by MuseNote plan V3_2_0_52 (root cause RC55, finding W61). The MusicXML
reader gave a direction or chord symbol whose `<offset>` takes it past its bar's
end a time stamp past the bar (MEI's are from 0, the left barline, to the right
one), and the engine moved the bar's end to it (`MeasureAligner::GetAlignmentAtTime`
→ `SetMaxTime`): the bar played its notes and then waited (Wave: eight bars,
about 63 beats of silence; Breathless v2, I Know Where I'm Going, Petit Papa
Noël). The reader records each bar's right barline as a time stamp and the unit
of its meter; at placement a mark past its bar's end goes into the following
bar its time falls in, at its beat, as it already times a mark inside its bar
by its offset; past the last bar, at its right barline. One placed before its
bar's start (a negative offset) goes back to the earlier bar its time is in;
before the first bar, at its left barline. A jump or a sign stays in its own
bar at its barline: its sound takes effect where the file gives it. A mark
that spans keeps its end, counted from the bar it now starts in.

Cases (all four patches): `test_tb34_bar_lengths_engine.cpp`: a chord symbol
past its bar, mid-score, in the last bar, and from a 4/4 bar into a 6/8 one;
words bars past their own, and before their bar's start, and before the first
bar; a jump past its bar (the score and its MEI twin alike); a rest with no type
of two beats, of one beat before a dotted half, of five beats (no value makes
them), hidden, and one that fills its bar (must not change); a bar of empty
space in 4/4 and 3/4; a 3/4 bar repeated after a 4/4 one, Those Were the Days'
shape (the restated meters in order, 2/4 4/4 2/4 4/4, none where the 4/4 is
written), a clef restated before a repeated bar. Each failing on tb.33. Breaks,
each caught: no placement by time; a jump carried; the next bar's meter
ignored; no carry back before a bar's start; a typeless rest whole-bar again;
a hidden one a bar of space; no ratio for ticks no value makes; mSpace timed
for nothing; nothing restated; the score's first definition unread; the
definitions between two parts not counted; copies not traced to their part.
Native suite 342 of 342; with asserts and the address sanitizer 342 of 342;
the engine with asserts over every live song and the cases (2,768 of 2,768).
Log-format audit: 0 calls. Parity tb.33 to tb.34: 88 of 22,086 outputs differ,
in 42 scores, each judged: the songs of RC55 to RC58 and their superseded
versions play their bars at their files' lengths (Wave, Breathless and v2, I
Know Where I'm Going, Petit Papa Noël, What Makes You Beautiful, Green Onions,
Fatback, Those Were the Days and v2, Caresse sur l'océan); 24 scores add a time
signature to their MIDI where a part played again changes meter (their notes
the same); marks before their bar's start move into it or an earlier bar
(Always Look On The Bright Side Of Life, Non, je ne regrette rien and v2);
bars of empty space are laid out as whole bars (All Through the Night's last
chord symbol, drawn past the final barline, now stands in its bar; Goldfinger
and v2 and an MEI fixture pixel-identical, the drawing's own generated ids of
systems and their clefs moved). The annotation locator: 0 failures, every note
id kept (477,334). Seeded ids 3,093 of 3,093. MuseSync's songs: every note the
same, all 33. MuseNote's guard `bar_times.py`: over list 9, rules 1 to 3 name
56 songs on tb.32 and none on tb.34; its census names 44 (finding W73, open).

**Upstream status**: not offered (patches 69 to 72).

### 68. A bar is the bar it was read in, not its number (tb.33)

Found by MuseNote plan V3_2_0_51 (root cause RC54, finding W59). A MusicXML bar's
number is a token, and it may repeat in a part (MusicXML 2.0 files from Sibelius 6
number a section from 0 or 1 again). The MusicXML reader filed every control
element (chord symbols, words, dynamics, ties, slurs, fermatas, ornaments, pedals,
octave lines, tempos, rehearsal marks, figured bass, the jumps a `<sound>` gives:
31 filing sites) under its bar's number, and placed each into the first bar with
that number; clef changes, a slur stop read before its start and the dynamic that
dashes extend were matched by number too, and a multi-bar rest's closing barline
was filed under its 0-based position. Now each element is filed under the bar
being read (`m_controlElements` holds `const Measure *`, so the compiler refuses a
site that passes a number); `AddMeasure` records which bar of the score each bar
read went into (itself; the first part's bar a later part's bar was merged into;
none where "Mismatching measure number" drops it), and placement, the clef queue,
the slur match and the dashes' search go through that record. The multi-bar
rest's barline is filed under the rest's own bar. Bar numbers stay the bars'
labels (`@n`) and the numbers in warnings; objects are built in the same order.

Cases: `test_tb33_bars_numbered_alike_engine.cpp` (bars numbered 1 2 1 2: a chord
symbol, words and a tie in the second 1; dashes there that extend no dynamic of
the first; a slur stop in the first 1 that does not end the second's slur; clef
changes mid-bar and at the bar's start; a Fine given by a sound, the play ending
there, the score and its MEI twin alike; a later part's chord symbol on its staff;
a fermata on a multi-bar rest's closing barline), each failing on tb.32. Breaks,
each caught: placement by number, the clef queue by number, the slur match by
number, the dashes by number, a later part's bar not resolved, the multi-bar
rest's barline by its position. Native suite 335 of 335; with asserts and the
address sanitizer 335 of 335; the engine with asserts over every live song (2,767
of 2,767). Log-format audit: 0 calls. Parity tb.32 to tb.33: 14 of 22,086 outputs
differ, all of the three scores numbered alike (A Ghost Of A Chance and
Overprotected: their MEI and page; the Star Trek: The Next Generation theme: its
MEI, page, MIDI, pitches and timemap: its ties tie their own notes and its
opening bars play their file's lengths); the annotation locator: 0 failures,
every generated id kept. Seeded ids 3,093 of 3,093. MuseSync's songs: every note
the same, all 33.

**Upstream status**: not offered.

### 67. A repeat played after the jump plays as the first time, and its Fine or To Coda is taken (tb.32)

Found by MuseNote plan V3_2_0_48 (root cause RC47). A Fine (or a To Coda) in a
first ending is reached after a D.C. or a D.S. only where the repeat is played
again after the jump: MusicXML marks that on the repeat sign, `after-jump="yes"`
(its default is no: after the jump the last ending is played, as MuseScore plays
it too). Files so marked were played wrong by the one order-of-play rule
(`WriteOrderOfPlay`, every format):

- Where a jump landed, the repeat start last met was kept: a D.C. into a repeat
  with no start sign, played again after the jump, began its passes at a later
  repeat's start and ran off the end of the parts (Maple Leaf Rag so marked
  ended the process). Now the repeat a jump lands in starts at the last repeat
  start at or before where it lands, or at the score's beginning, as a repeat
  end with no start goes back; its passes are counted from there.
- After a jump back, a Fine or a To Coda in an ending was asked of the endings'
  last part alone, so one in a first ending was passed. Now it is taken the
  last time that ending is played, at the end of the last pass it names (a To
  Coda that names its times keeps its own rule). MuseScore's playback takes them
  on their volta's last playthrough.

Cases: `test_tb32_after_jump_endings_engine.cpp` (each MusicXML score and its MEI
twin played alike: Maple Leaf Rag's shape and King Of The Road's, a Fine in a
first ending marked after-jump; the same unmarked, the standard's default; a To
Coda in a first ending; a Fine in the repeat's own bars, taken on its last pass;
a repeat with no start sign played after the jump), each failing on tb.31 (the
first and the last ended the process). Breaks: each caught (the repeat start
under the sanitizer, a container overflow, and in release, a segfault). Native
suite 328 of 328; with asserts and the address sanitizer 328 of 328; the engine
with asserts over every live song and the six songs marked after-jump (2,773 of 2,773).
Log-format audit: 0 calls. Parity tb.31 to tb.32: 6 of 22,086 outputs differ, all of one score, The Fool On The Hill (its coda ends with a repeat with no start sign; after the coda its pass is counted from the jump, so its second ending is played: its MEI, MIDI, pitches and timemap); the annotation locator: 0 failures, every generated id kept. Seeded ids 3,093 of 3,093. MuseSync's songs:
the same order, all 33..

**Upstream status**: not offered.

### 66. A jump written as its words, or a target as its sign, is played (tb.31)

Found by MuseNote plan V3_2_0_46 (root cause RC42): the MusicXML reader read a
jump only from a `<sound>`. Many exporters write a jump as its words alone
("D.S. al Coda", "To Coda", "Fine") and a segno or coda as its sign alone
(MuseScore 0.9, Sibelius 4 and 5, Finale 2006 to 2012: 134 of MuseNote's
songs), and such a song played straight through. MuseScore's own importer
(`importmusicxmlpass2.cpp`, `handleRepeats`) honours a direction's `<sound>`
always, and reads its words only where it has none, by a fixed vocabulary
(`matchRepeat`).

- Words are a jump when the whole text, lowered and its spaces removed, is
  one phrase of that vocabulary: D.C., Da Capo, D.C. al Fine, D.C. al Coda,
  D.S., Dal Segno, D.S. al Fine, D.S. al Coda, Fine, Segno, To Coda, Coda;
  a roman numeral, or D.S.S., names a second segno or coda (`@label`
  `segnoii`, `codaii`). Text that is no such phrase is no jump ("D.S. and
  fade", "voice tacet on D.S."). The direction is typed by its jump, so the
  score and its exports hold it.
- A segno or coda sign alone is its target.
- A score whose `<sound>`s give a kind of jump or target (a direction's, or
  a measure's own, which MuseScore does not read) plays that kind by them:
  its words and signs of the kind are print. (Chi Mai v2: "Fine" written at
  the end of bar 36 beside the final bar's `<sound fine>`; read as a second
  Fine, the play stopped a bar early.) A sign that is print is drawn in an
  untyped `<dir>`: as a repeat mark it would be a target in the MEI, and
  every export would play to it. A sign drawn in a `<dir>` (print, or a jump
  drawn as its sign, patch 64) is drawn above the staff where its file places
  it nowhere, as a repeat mark is (a direction's own default is below:
  Beautiful's sign moved under the staff).
- A coda sign in a measure that holds a To Coda is that To Coda's sign ("To
  Coda ⊕"): a To Coda never lands in its own bar. MuseScore keeps one coda
  mark in a measure (`measureHasCoda`); here no `<sound>` is overridden.
- Order of play, for every format: a jump that names its target by the
  default label of its kind ("segno", "coda": words name none) goes to the
  first target of its kind where none has that label. (Eight songs give
  their segno by a sound labelled with its bar, `segno="34"`, and the D.S.
  in words; MuseScore labels every segno alike.) One naming another label
  is not taken.
- Changed with it: tb.28's case "a sign that is a sign stays one" expected
  a second segno with only an empty `<sound/>` to stay a repeat mark; it is
  print now, so the MEI no longer holds a target the file does not play.

Cases: `test_tb31_jumps_in_words_engine.cpp` (each MusicXML score and its MEI
twin played alike: every phrase, spacing and case, a sign alone, numerals,
D.S.S., a sound winning, phrases that are none; the kinds a score's sounds
give; a print sign; a To Coda's sign; a print sign placed above; a D.S. and a To Coda in words to
targets labelled by their bars; a label that names another), each failing on
tb.30. Breaks: each caught (one inert: dropping the check that the whole text
is the phrase, which `regex_match` already holds). Native suite 324 of 324; with asserts and
the address sanitizer 324 of 324; the engine with asserts over every live song
(2,765 of 2,765). Log-format audit: 0 calls. Parity tb.30 to tb.31: 736 of 22,086 outputs differ, in 141
scores: 49 live songs play otherwise by design (each judged against its marks:
18 now play their jumps, 31 play their marks as written and their files are
wrong), and 7 superseded versions likewise; the other 85 change in their MEI
and page only (words typed, signs print), timing and pitch the same. Where a
sign becomes print its song's generated ids move (383 of 477,334 notes);
annotation locator: 0 failures. Seeded ids 3,093 of 3,093.
MuseSync's 33 songs: the same order.

**Upstream status**: not offered.

### 65. The score keeps what its file says of its order of play (tb.30)

Found by MuseNote plan V3_2_0_45 (root cause RC41): the engine's MEI kept a
jump's kind and a repeat's sign, not what the file says of them. The times a
jump is taken, the label of the coda or segno it goes to (a coda's or segno's
own), a repeat's count and whether it is taken after a jump lived only in the
order of play (MEI's `<expansion>`); a jump given by a `<sound>` with no
direction left no mark. Every export of the score, and the score read again
without its order, played another order.

- The MusicXML reader keeps on each mark what its sound says: `@label` where
  the label is not "coda" or "segno"; a `@type` token `times-2.3` for a
  jump's named times (dots between the numbers: the engine reads "1-3" as a
  range). The measure of a repeat end keeps `repeat-N` for a count other than
  two, and `after-jump`. A jump that no mark carries (a sound of the measure,
  a direction's second jump, also in the bars of a multi-bar rest) gets a
  `<dir>` of its kind with nothing to draw.
- The rule for a score with no order of its own reads all of them: a mark by
  the first token of its type, a coda or a segno given in words as one (only
  the `repeatMark` signs were), and every jump a measure holds.
- The tokens are written and read in one place (`vrv::order`).

Cases: `test_tb30_order_in_the_score_engine.cpp` (each MusicXML score and its
MEI twin played alike: a jump's times in a repeat and at a repeat's end; two
labelled codas; a coda in words; a count of three; a repeat after the jump;
a jump by a sound alone; a direction's second jump), each failing on tb.29.
Breaks, all nine caught. Native suite 320 of 320; with asserts and the
address sanitizer 320 of 320; the engine with asserts over every live song.
Parity tb.29 to tb.30: of the outputs present in both (the corpus gained the
49 files MuseNote published the same day), 495 differ, in 36 scores: their
MEI by the attributes alone, their page by the labels' tooltips and, in the 5
with a jump by a sound alone, an empty group; timing and pitches the same
(three timemaps by ids only). Annotation locator: 0 failures. Seeded ids
3,093 of 3,093. MuseSync's 24 songs: the same.

**Upstream status**: not offered.

### 64. A jump is what its sound says, taken the times it names, as many as its barline holds (tb.28)

Found by MuseNote plan V3_2_0_44 (every song played in full; root causes RC34,
RC35, RC36, RC38, RC39), each shown on a small correctly marked file before it
was changed:

- MusicXML (RC34): a direction that shows a coda sign or a segno and no words,
  whose sound is a jump (`tocoda`, `dalsegno`, `dacapo="yes"`), is that jump: a
  `<dir>` typed by its sound holding the sign as a symbol, as words with a sign
  are. It was a `repeatMark` of the sign: the score held a second coda or segno
  and no jump, which lived only in the order of play, so every export wrote the
  sign. A sign whose sound is a sign stays a `repeatMark`.
- Order of play (RC35): a jump that names its times (`time-only`, "which times
  through the repeated section the sound applies") is taken the time its part is
  played that it names, every time counted, its repeat's passes too, and as soon
  as that time comes: in a pass of a repeat the rest of it is not played. Only
  the returns to the part were counted, so a To Coda "3rd time" in a passage
  played twice by its repeat and once after the D.S. was never taken, nor a To
  Coda "2nd time" in a repeat. A jump that names no times keeps its meaning (a
  D.C. or D.S. the first time, a To Coda the time after the jump back).
- Order of play (RC36): a part holds every jump its barline is given (MusicXML
  lets a barline hold a To Coda for the second time and another for the third);
  the rule takes the first whose time it is. The reader kept the last.
- Order of play (RC38): a repeat whose closing sign says `after-jump="yes"`
  plays its passes and endings after the jump as the first time. Where the sign
  closed an ending only the last ending was played; the mark was read on a plain
  repeat alone.
- MusicXML (RC39): the bar that begins a multi-bar rest is read on after its
  attributes for its directions and sounds, and so are the bars the rest spans,
  into the rest's measure (a start at its start, a jump at its end, as its
  barlines are its last bar's); also where another part begins the rest. A
  segno, a To Coda, a D.S., a tempo or words there were lost.

Cases: `test_tb28_jump_times_engine.cpp` (the three signs drawn for jumps, in
the order, the MEI and the MEI played without its order; times through a repeat
and a return, in a repeat, at a repeat's end, by the returns alone, and none
named; two jumps at one barline, as two directions and as a sound of its own; a
repeat taken after the jump with endings, and without the mark; a segno and a
D.S. in multi-bar rests; another part's words in one), each failing on tb.27.
Breaks, each caught, but one that cannot change an order (a named-times jump
judged by its returns as well: it is taken by its plays first). Native suite 315
of 315, also under the address sanitizer. Parity tb.27 to tb.28: 81 of 21,743
outputs differ, in the 13 scores above, each judged against its file: the six
signs (MEI, SVG and ids; timemap and pitch map the same but for ids), the seven
rests (the marks added; notes played the same but Superstition's, 151 to 245 by
its jumps; four tempos read). Annotation locator: 0 failures. Seeded ids 3,044
of 3,044. MuseSync's 24 songs: the same order and MEI.

**Amended (tb.29, the same day):** the reader asked every direction's sound
whether it is a D.C. through `HasAttributeWithValue`, which asserts its node,
and a direction with no `<sound>` has none: a build with asserts ended on every
MusicXML file with such a direction (MuseNote root cause RC40, found by
MuseNote's check in its debug app; a release build read it as before, and
every check above was a release build). The sound is asked only of a sign with
no words that has one. Checked since with asserts on: the native suite under
the address sanitizer, and the engine over every corpus song and MuseNote's
corrected files (load, every page, MIDI, timemap, MEI). Parity tb.28 to tb.29:
no output differs.

**Upstream status**: not offered.

### 63. An ending is played in every pass its label names and its signs reach (tb.27)

Found by MuseNote's ABC export gate (plan V3_2_0_42; finding W56, root causes
RC26, RC27 and RC29), all three in `WriteOrderOfPlay` and its `parseInts`:

- `parseInts` read a list only where commas stood between its numbers: an
  ending labelled "1.2." was played in the first pass alone, "2.3." in the
  second, "1-5" in passes 1 and -5. It now reads every number and every range
  whatever stands between them ("1, 2", "1.2.", "6.", "1-5", "1–5"); a range
  past any sense is its first number, as the ABC reader reads one, and a number
  an int does not hold names nothing (it ended the list).
- Read right, "2.3." showed what the misreading hid: the rule played every pass
  the endings name, as if a sign sent the play back for each. Where one ending is
  played in two passes in a row, the play now goes back only for a repeat sign at
  the end of the ending just played, a sign further on, or an ending further on
  still to be played (a file that leaves out the sign before its next ending, as
  before). Otherwise the repeat is left there, and what the endings name after it
  is the time after a jump back, played as their last ending (I Wanna Be Loved By
  You: "2.3." with the Fine in it, its third time after the D.C.; She Will Be
  Loved: "2, 3", wrong since patch 56). The sign at the end of a last ending
  (patch 61) is not followed once the repeat is left.
- A sign further on, after plain bars, brought round an ending for several passes
  even where that ending closes with a sign of its own: its second time was passed
  over and the next ending played in its place (Vaya Con Dios, Happy Together).
  Only an ending with no sign of its own is now brought round so.

Cases: `test_tb27_ending_labels_engine.cpp` (each form of label, in MusicXML and
as MEI with no order of its own; ABC ranges and lists; a last ending for two
passes with a jump, without one, and closed by a sign; a file that leaves out
the sign before its next ending; a repeat left there and an earlier ending's
count; an ending with its own sign and a stray one further on). Native suite 310
of 310, also under the address sanitizer. Parity tb.26 to tb.27: 41 of 21,743
outputs differ, the MEI, MIDI, timemap and pitch map (and locator copies) of A
quoi ça sert l'amour, Chan Chan, It's My Party, Please Help Me I'm Falling,
She Will Be Loved, Vaya Con Dios and Happy Together, each judged against its page;
no page and no note id. Seeded ids 3,044 of 3,044. The guard
`tool/export_gate/returns_by_signs.py` (MuseNote): the play goes back only where
a sign sends it, in every corpus score (tb.26: She Will Be Loved).

**Upstream status**: not offered.

### 62. A tie joins a note to the next note of its voice (tb.26)

Found by MuseNote's ABC gate and measured by its tie guard (plan V3_2_0_39;
finding W55, root cause RC21). The MusicXML reader paired a tie by pitch and
reading order, not by the notes it joins: a stop closed the last open tie of
its pitch in its layer, or else, at the bar's end, any open tie of its pitch
begun earlier; an open tie stayed open across bars, and across parts (the
stack was never cleared between them). So a start whose next note did not stop
it was ended by a later note of its pitch, one to 79 notes on (41 ties in 27
songs: the notes between were not heard as written, an arc was drawn over
them); a one-note tie (MusicXML 4.0: start and stop on one note, into a repeat)
tied its note to itself and silenced it; a part's open tie could be ended by the
next part's first note of its pitch.

- Every note and drawn rest takes the next place of its voice as it is written
  into it: a chord one place, a grace note none of its own (it stands with the
  note it leads to), a rest not drawn and a `<forward>` none (gaps, not
  notation). By places, not by the file's ticks: a `<backup>` inside one voice
  (Angie) lets two notes begin together by the ticks that the engine writes
  and plays one after the other.
- A tie in its own voice ends on the note at the next place after its start;
  into another voice, on a note that begins where its note ends by the ticks,
  or at the next bar's start where its note ended at the bar line. Its own
  voice first. A stop read before its start is matched at the bar's end by
  the same rule.
- A tie that ties nothing is left out, said in the log: its voice went past it,
  or it waited one bar for its voice in vain, or its part ended.

MusicXML: the start on one note, the stop on the next; MEI: notes "of the same
pitch [that] form a single note with their combined rhythmic values". A rule by
ticks alone would have dropped 8 ties the page rightly shows, where a file has
an invisible `<forward>` between a tie's notes.

Cases: `test_tb26_ties_next_note_engine.cpp` (the next note, over the bar line,
in chords; a start its next note does not stop; over a rest; a one-note tie;
into another voice at its end and not; an invisible gap and a hidden rest; a
voice that skips a bar; a part's end; grace notes), and the case of
`test_midi_document_engine.cpp` that pinned the old pairing on purpose,
changed as its comment asked. Nine deliberate breaks, each caught; the suite
under the address sanitizer. The guard (MuseNote's
`tool/export_gate/ties_join_next_notes.py`): every tie of the 3,024 corpus files
ends on the next note of its voice (45 did not); 1 tie into another voice,
judged by hand. Parity tb.25 to tb.26: 1,303 of 21,743 outputs differ: the MEI,
page and MIDI of the 31 files the guard named; and the MEI and page of 287
more, which lose 3,022 ties with a start and no end, each an empty group
(checked element by element: nothing else). Seeded ids 3,044 of 3,044.

### 61. A repeat sign on the page is played (tb.25)

Found by MuseNote's order gates (plan V3_2_0_38; findings W54 and W51, root
causes RC19 and RC20). Two causes behind one symptom, a repeat sign on the
page that the order of play never took (26 songs):

- `WriteOrderOfPlay` took a repeat's passes from the pass numbers its endings
  name, and nothing else. A repeat sign at the end of the last ending of its
  group (a first ending closed by a repeat sign with the second time through
  unmarked, Anastasia's shape; or one standing alone before plain bars) sent
  the play back on the page and never in the music. Now the passes after that
  ending's, up to the repeat's count, play the repeat's music and go on after
  the endings. The count is taken from the pass the repeat is in when it
  reaches the endings: a repeat that has played its passes by endings before
  (a second "1." after "1." and "2.") is not taken again. Passes the endings
  skip between their numbers (a "1." then a "3.") are not made up: nothing in
  such a file says what the missing pass plays.
- At a barline that holds an ending's stop and a repeat sign, the MusicXML
  reader gathered both into one section stop and, where it was an ending's,
  kept the ending's number and dropped the repeat: the part's count fell to
  once. Where no ending began (a stray stop, the file's fault: El Choclo,
  Help!, Without You) the repeat was not played at all; where the sign closes
  an ending its times were lost. The count is now kept with the ending.

Cases: `test_tb25_repeat_signs_engine.cpp` (MusicXML and MEI with no order of
its own: a lone first ending closed by a repeat sign, after plain bars, a lone
"2", no repeat start, `times="3"`, stray stops, and what must not move:
`[1 :| [2`, `[1 :| [3`, three passes, a repeat that has played its passes, a
D.C.), four deliberate breaks each caught, the suite under the address
sanitizer. The guard (MuseNote's `tool/export_gate/repeat_signs_played.py`):
every repeat sign of the 3,024 corpus files is played, or is explained (an
ending's sign whose repeat has played its passes; 8 signs in a coda, found with
it and left for their own plan: the rule keeps "after a jump" for the rest of
the score, W60). Parity tb.24 to tb.25: 186 of 21,743 outputs differ, MEI
`<expansion>`, MIDI, timemap and pitch map of those songs only; seeded ids
3,044 of 3,044. Hand-written ABC tunes: 984 to 988 of 1,037 play as abc2midi
plays them, none worse.

### 60. Every tie, slur and line of the score as played is judged by the order of play (tb.24)

Found by MuseNote's ABC gate (plan V3_2_0_34; finding W53, root cause RC18), and
measured over the corpus before the fix: 330 ends wrong in 217 songs. The
expansion writes the order of play by cloning sections one after another. As
each clone was made, `UpdateIDs` pointed a copied element's end at the latest
copy of its end made so far; an end given as a count of bars (`@tstamp2`)
counts, in the score as played, played bars. Nothing judged either against the
order: (a) where the end's bar was cloned after the start's, a copy ended on an
earlier pass's note; (b) where the play never reaches the end in that pass (a
jump back, a Fine) it still ended on a note already played. 500 Miles held its
last note 1.5 quarters past the end of the song; in Sweet Dreams and Bolero a
tied note attacked again on the second pass.

- `Doc::ExpandExpansions` takes each measure's place in the score as written
  before `Expand` moves anything, and after it calls
  `ExpansionMap::FollowSpansInOrder` over the score as played.
- From an element's start the play goes on while it stays within the bars the
  element spans on the page and its start is not played again (that is the
  next pass, with its own copy). What joins notes (tie, glissando, beam across
  bars) ends on the copy of its end reached there, and is taken out of a pass
  where none is; what spans music ends on the copy reached there, or on the
  last note, chord or rest it covers before the play leaves its bars. A count
  of bars is written again as the count of played bars; a beam's note list
  follows the copies played. Starts were measured right and are not changed.

This is MusicXML 4.0's account of a tie's sound across a repeat (`<tie>` apart
from `<tied>`, `time-only`) and MEI's (one tie per ending, a tie back over a
repeat): a tie sounds where its note is followed, in that pass, by the note it
joins. MEI's two ties into two endings and a tie back to a repeat's start need
no case of their own.

Cases: `test_tb24_spans_in_order_engine.cpp` (ties over a repeat sign, into the
bar after Fine, into each ending, back to a repeat's start, three passes with
the end's bar copied after the start's; octave lines over a repeat and over a
whole repeated passage; slurs and hairpins by count of bars; beams across bars
with their note lists), ten deliberate breaks each caught, the suite under the
address sanitizer. The corpus guard (MuseNote's
`tool/export_gate/expanded_spans.py`) judges every spanning element of every
song as played: 0 wrong (330 before). Parity tb.23 to tb.24: 227 of 21,743
outputs differ, all MIDI, every one a song the guard named for a tie; seeded
ids 3,044 of 3,044. Found with it, not this patch's: a MusicXML file that
numbers two measures alike gets ties in the wrong measure (W59, 5 ties in 2
songs; the reader places a control element by its measure's number).

### 59. An ABC file told by its tunes (tb.23)

Found by MuseNote's check of the rebuilt reader in the running app (plan
V3_2_0_34, step 4; finding W58): the app hands a stored score to the engine
without naming its format, and the engine told ABC by its first character only
(`X`, or `%` and `a`). ABC 2.1 lets a file begin with empty lines, free text,
comments and a file header before its first tune (2.2): the Nottingham Music
Database's files begin with an empty line, many files with a comment. Such a
file was taken for MEI, for PAE ("%" and a space), or for GABC when it held a
"%%" directive (the GABC test's comment said "%%" cannot appear in ABC; ABC's
stylesheet directives begin with it).

- `IdentifyInputFrom`: a text whose first `X:` line comes after nothing but
  empty lines, `%` lines and information fields is ABC. Plaine & Easie has no
  `X:` line; a GABC header's names are words.
- The reader reads the file header (the fields and directives a file begins
  with, up to its first empty line) and sets it at the head of every tune
  (2.2.2: "used to set default values for the tunes in the file").

Cases: `abc_standard.table` rows loaded without naming the format (an empty
line first, a comment first, a file header first) and a case that PAE, GABC
and Humdrum keep their own. Measured: of 1,055 hand-written files and tunes
read by detection alone, 345 were read before, all now; parity 0 of 21,743.

### 58. The ABC reader rebuilt on the standard (tb.22)

MuseNote's root cause RC6 (plan V3_2_0_34): the reader had no model of a tune
and no account of the standard. It wrote each character it met into one layer
of one staff; a voice, an ending, a change of key, a part had no place, and
what it did not know it passed over. Six patches (7, 13, 22, 31, 41, 49) fixed
it symptom by symptom.

**Two halves** (`src/ioabc.cpp`; the header keeps only the class):
- namespace `abc` reads the text into tunes: the fields with their scope (the
  file, a tune, a voice, a point in the music), the voices, each voice's bars,
  and in each bar its events (notes, chords, rests, spaces, bar rests) with what
  belongs to them (lengths, signs, ties, grace groups, tuplets, decorations,
  texts, syllables, changes of key, meter, clef and tempo). A note's sound is
  worked out once, by ABC's rule.
- the writer makes the score: staves from `%%score`/`%%staves` (voices in round
  brackets share a staff; braces and brackets group staves), bars across all
  voices, `<ending>`s, a length as the notes it takes (tied pieces down to a
  1024th, the shortest value with a written form), beams and tuplets as ranges,
  marks where they stand (a jump written before a bar line is its bar's), the
  name of a part as a rehearsal mark, and the order of play by
  `WriteOrderOfPlayFor` (patch 57), with the counts of the colons and the order
  of the parts (P:, single upper-case letters, an order in the standard's
  grammar only).
- Files with no version, or one before 2.1, are read loosely (12.2): `+...+`
  is a decoration of 2.0 or a chord of before 1.6. A file of 2.1 has neither.
- What is not read is said in the log, once a kind; the reserved characters are
  ignored and said (8.1).
- Character tests are ABC's own (ASCII). `isspace` followed the C locale and
  said yes to 0xA0, the second byte of "a grave": a title lost it (MuseNote W46).
- No measure numbers: ABC gives none, and a mark stored on an ABC score knows
  its bar by its notes.

`WriteOrderOfPlayFor` takes the repeat counts and a playlist of stretches; a
part starts after a stretch's end too, so a stretch is played to its end and no
further.

**Cases:** `abc_standard.table` in the monorepo (152 constructs of ABC 2.1: 147
read, 5 knowingly not read with their reasons), and the existing ABC cases, six
of them restated where the standard reads otherwise than the old reader (each
says "since tb.22"). 32 deliberate breaks, all caught. 286 native cases, also
under the address sanitizer.

**Measured:** tool/parity, tb.21 against this: 21,743 outputs, 194 differ, all
the ABC inputs' MEI. MuseNote's ABC export of 2,765 songs read back: 2,359 play
the same in every aspect (56 before). 1,037 hand-written tunes (the Nottingham
Music Database) against abc2midi: 984 the same (603); each of the 53 left read
against the standard's text. Locators of stored ABC scores, old reader against
new: 99.6% of notes kept (hand-written tunes), 93% (MuseNote's exports); every
note that moves is one the old reader misread.

### 57. One rule for the order of play (tb.21)

MuseNote's root cause RC15 (plan V3_2_0_34), found while preparing the
rebuilt ABC reader: the engine worked the order of play out in two places.
`MusicXmlInput::CreateExpansion` had the rule with endings and jumps
(patches 46, 56); every other format went through
`ExpansionMap::GenerateExpansionFor`, which knew repeat signs only and
looked only at measures that stand directly in the score's one section.
So an MEI, ABC or Humdrum score never played an ending in its pass and
took no jump, and an MEI file whose measures stand inside `<ending>`s or
sections of the section played no repeat at all (a trial: 95 notes of a
song of 188).

**The rule is one function**, `WriteOrderOfPlay(play::Sections &)` in
`expansionmap.cpp`: the body of `CreateExpansion`, moved unchanged, over
the score as a run of parts. The part types (`EndingInfo`, `RepeatInfo`,
`JumpInfo`, `FineInfo`, `SectionInfo`) moved with it into namespace `play`
(`expansionmap.h`); namespace `musicxml` names them by alias. The MusicXML
reader gathers its parts while reading, as before, and asks the rule.

**`GenerateExpansionFor` builds the parts from the score as it stands**:
its measures in score order, through sections and endings; a new part
where a container (a section, an ending) or a repeat starts, at a segno or
a coda, and after a repeat end, a jump or a fine. Marks: a `repeatMark` by
its `@func`, and a `dir` typed as the MusicXML reader types the jumps it
reads (`dacapo`, `dalsegno`, `tocoda`, `fine`). Every part of an ending is
the ending's (one a mark divides is played whole in its passes). MEI holds
no repeat count and no labels: a repeat is played twice, a D.C. or D.S. is
taken once, a to-coda on the second visit, the labels are "segno" and
"coda". Each part gets the element the order names: the section or ending
that holds just its measures where that is a child of the score's section,
otherwise a new section there. A score with no repeat end, no ending and
no jump is left as it stands. Still refused: editorial content, and more
than one section directly under `<score>`. `CreateSection` is gone.

**Cases:** `test_tb21_one_order_engine.cpp` in the monorepo
(`corelib/verovio/test/native`): scores said in MusicXML and as MEI with
no order of its own (the engine's MEI, its `<expansion>` removed), which
must play the same; MEI as another program writes it; what the general
rule played rightly before. 13 deliberate breaks, 11 caught, 2 showed
conditions that could not matter, which were removed.

**Measured:** tool/parity, tb.20 against this: 21,743 outputs, 0 differ
(beside songs added to the corpus since). All songs' MEI with the order
taken out, read again: 2,744 of 2,765 play note for note as the song.
The 21: 13 files hold an ending stop at a repeat sign with no ending open,
where the MusicXML reader drops the repeat and the MEI plays it (MuseNote
finding W51); 5 give a jump by `<sound>` alone, which the MEI does not
hold; 2 repeat three times; 1 has endings whose numbers disagree.

**What changes for a user:** a score that is not MusicXML and has no
`<expansion>` (an MEI or Humdrum file, a score made in an editor that
writes MEI) plays its endings in their passes and takes its jumps.

### 56. An ending is played in its own pass (tb.20)

MuseNote's finding W49 (plan V3_2_0_33): in 257 of its songs the first
ending was played on every pass. Their files bracket the first ending
over one bar and put the repeat sign a bar or more later, in no ending
(MuseScore 0.9.5, where a bracket dropped on a bar covers that bar).
`MusicXmlInput::CreateExpansion` gathers the endings of a repeat only
while they stand one directly after the other; with plain bars between,
the first ending was ordinary music to it, and the repeat sign played
everything from the repeat's start again, the ending numbered 1 too.

The files are wrong in themselves (the bracket was meant to reach the
sign) and are corrected in MuseNote's catalog. This patch is the engine's
part: whatever a file brackets, an ending is not played in a pass its
number does not name.

- **The passes of a repeat are counted** from its start (a repeat start,
  one inside an ending, or the beginning). Where a repeat sign or a
  further ending sends the music back, an ending in the bars played again
  is played only if its number names that pass. An ending with no number
  names no pass and is played as before; an ending the repeat itself
  starts in is that repeat's own music and is always played.
- **One ending for several passes** ("1, 2") comes round by the repeat
  sign at its end. Where that sign stands further on, after plain bars,
  the sign brings it round in the passes it names, and the ending's own
  group does not play it a second time. With no sign after it at all it
  is played as before.
- **After a jump back** the last ending of a repeat is the one played, as
  before, also when plain bars stand between the endings: an ending
  followed, before any new repeat start, by one whose numbers go on from
  its own is not the last. One that starts its numbers again belongs to
  another repeat.

Nothing is guessed about where a bracket should end: the bars between a
short first ending and its repeat sign are plain bars and are played in
every pass.

**Measured** (tool/parity, tb.19 against tb.20): 1,627 of 19,930 outputs
differ, all of 272 MusicXML scores: MIDI, timemap, pitch map, and the
`<expansion>` line of their MEI exports. No page differs and no other
line of any MEI. Seeded ids are the same on a fresh thread (2,785 of
2,785). MuseNote's count of the bars in the order they first sound is
the same for every score but one (Song For Guy, whose first ending only
its D.C. pass reached, and no pass reaches now).

**Cases**: `test/native/test_tb20_endings_engine.cpp` in MuseNote's
`corelib/verovio` (9 cases; 7 fail on tb.19, the other two hold what
tb.19 played rightly); 11 deliberate breaks, each caught; clean under
AddressSanitizer with libc++ hardening.

**Upstream status**: not offered.

## Upstream fixes judged (2026-11-19)

MuseNote's review of upstream 6.2.1, 6.3.0, 6.4.0, 6.4.1 and develop to 7f9e3651d (2026-11-18), for its W112, the base
move, which waits for MuseNote 3.3.0 (the owner, 2026-11-19). Taken onto this branch at tb.49: patches 103 to 108.
For the base move: the target is 6.4.1. Tools and notes: `tb14-durable/verovio-upstream-notes` (merge-tree of this
branch onto each release, the conflicts blamed hunk by hunk).

**Taken at tb.49** (none moves a generated id): 6d5d4f85a, 15c17a299, 2387e3807 (patch 103); 8300807c9, the direction
half of af2adb2a7 (104); 8339461f8 (105); c8582c622 (106, develop); 61866183d (107); ad1570a6d (108, develop).

**Upstream has the fault this branch's patch mends (the patch drops or is replaced at the base move):**
- patch 3: beeeb2150 (6.3.0), the same commit;
- patch 7: 485b6018a (6.4.0, an octave without its end); its toolkit half was already replaced by patch 84;
- patch 9: e918f18ec (6.4.0, a pedal without its start), short of the alignment check; the layer check is ours alone;
- patch 68: 1f51c826a (6.3.0), the same fault (RC54) mended by bar count, not by bar; patches 64 to 66, 69, 94, 98,
  99 and some of 80 to 83 take a bar and are re-ported to it;
- patch 18: the `<alter>` series (d11c392fb, 2d0dea2d3, 4d76e16af, e59ec90d6, a761ed4bd in 6.3.0; c2f730f00 in 6.4.0),
  the same rule (the file's alter is the sound) built otherwise: it drops empty and natural accids, so ids move;
  patch 50 stands on 18; 6.4.1 has a regression of it, #4567 (an accidental-mark changes the next note's pitch), mended
  on develop by 6b49a5a66;
- patches 28 and 40: 3fe7f1ad3 and f1998d2b0 (6.4.0), the same faults mended otherwise;
- patch 91: eb00ec45a (develop), the same fault (nested slurs) mended otherwise, and innermost first: its sort taken at
  tb.52 (patch 125);
- patch 93: a96989225 (develop), the same fault (a chord's beam), narrower than ours.

**Upstream goes the other way:** 8817c3033 (6.3.0) drops a trailing forward's space; patch 98 keeps the forward's time.

**Upstream changes that move generated ids (MusicXML):** 7e02fe4ea (no empty accid; 97.9 % of MusicXML note ids, the
fork study), a761ed4bd, 92b03ade9 and 7d781df87 (a verse at an extender's stop), bd1515b1a (a tempo from a bare
`<sound tempo>`), c2f730f00, f1998d2b0. The Score/Part split of 6.4.0 builds the same objects.

**To mend at the base move:** libmei reads numbers with `stof` and `stoi` from 6.3.0 (04cf3e934): an empty or
non-numeric number in an MEI file throws past every catch, and a double is read as a float (patch 90's read side);
6.4.0 draws an SVG placeholder (a circle) at every scoreDef, sb, pb and section inside a system, hidden only by the
stylesheet, which MuseNote's SvgPatcher removes; 6.3.0's new glyphs (Turkish accidentals) for the app's assets.

**Not taken, not needed by MuseNote or MuseSync:** the editor API and cursor; show-hidden; neume, mensural and
tablature work; page-based MEI; `<parts>`; `staffDef@num`; `--convert-attributes`; the `svgAdditionalAttribute` speed
work; 1712ca6f8 and 5e8dc3db8 (thread safety of the custom tuning and the object factory: one engine worker, and none
of the factory's users is used; 1712ca6f8 applies cleanly if it is ever needed); da57e000e (`getElementsAtTime`'s
page, which neither app calls); develop's font rewrite (it moves `data/` and writes text as text).

**Found by the audits of tb.49's classes, upstream develop still has it:** a tablature note's course sized the MIDI
writer's hold list (patch 107, ours); a `<staff>` the score does not have read past `m_octDis` (patch 103, ours); a
part's first `<staff-details print-object>` is never read (MuseNote's W116, open).

**Round 2, taken at tb.52 (2026-11-19, MuseNote plan V3_2_0_78; patches 114 to 128).** First a trial: upstream 6.4.1,
with this branch's patches 2, 88 and 6 only, against MuseNote's 422 native cases: on every one this branch is never
worse than 6.4.1; 6.4.1 mends 33 of them, partly 11, still fails 321, and crashes on 50 of their inputs. So the picks
are upstream fixes for faults the cases never covered, each found in this branch by a probe: 2fee90407, 44c85a898,
75df1a822, e2c687382, e2f797f22, 378720075, 0c9330162, 60a4472dc, 0b4b78a9b, d7b74259b, 20c1936cc (its articulation
half), 3d744d933, 90a440db7, 992d2e644, ede5a0f20, e2e5cd302 (6.3.0 and 6.4.0), 828f7264d, eb00ec45a (its sort),
53584d697 (develop), and f1998d2b0's delete (patch 127). None moves a generated id of MuseNote's songs; in three
shapes of file, ids after the fix move, as it builds what was dropped or drops what was wrong (a single TAB staff's
rests, a stemless tab note's duration sign, a grace group in an MEI tuplet). At the base move they drop, the develop
ones when upstream releases them; ours stay: patches 128, 123's bound, 121's technical guard.

**Left for the base move:** 975f7c28d (harmony text runs: every chord symbol's tspans change, no gain from MusicXML);
57f56d0da (an ending's `@label` drawn: no effect from MusicXML). **Not needed:** d1a5c019a (patch 62 already ties tab
notes), 8497ed330 (it needs 92b03ade9: both taken at tb.56, patch 136), 1712ca6f8.

**Found by the audits of tb.52's classes, upstream develop still has it:** a rest in a tab group timed twice (patch
128, ours; e2f797f22 brings it to MusicXML); a technical mark offered to a tabGrp (patch 121, ours); an ornament's staff
unbounded (patch 123, ours); no triangle notehead is drawn, `isotriangle` or any (MuseNote RC157, W141, open).

**Taken at tb.56 (2026-11-20, MuseNote plan V3_2_0_84; patch 136):** #4339 (92b03ade9, 8497ed330; 6.3.0) and
#4444 (7d781df87; 6.4.0), their lyric rule ported into `FollowSyl` (patch 85), and 20c1936cc's verse half. They
move no generated id of MuseNote's songs or MuseSync's (none has a stop); a user's file with stops reads the ids
after each stop once more.

**Taken at tb.58 (2026-11-21, MuseNote plan V3_2_0_86; patch 138):** bd1515b1a (#4443) and 5c7736156 (#4503), 6.4.0,
ported into `ReadMusicXmlSound`, with ours on them: a bare `<sound tempo>` builds a tempo only where it changes the
tempo in effect. They move no generated id of MuseNote's songs or MuseSync's (none of their bare `<sound tempo>`s
changes the tempo); a user's file whose bare `<sound>` changes it reads its ids after each new tempo once more.

**Taken at tb.59 (2026-11-21, MuseNote plan V3_2_0_88; patch 139):** d751fb2ed and 9473d055a (#4446), 6.4.0, each
conflict kept ours, with ours on them: the Humdrum export writes a syllable joined by a space with `&#160;`. They
move no generated id of MuseNote's songs or MuseSync's (no object is added); 46 elisions in 11 of MuseNote's songs
are drawn with the space their files give.

**Taken at tb.61 (2026-11-22, MuseNote plan V3_2_0_90; patch 144):** 90fc4d036 (#4565, develop, not yet released),
with ours under it, the syllable ink bounds of a09acec80 (#4405, otherwise not taken). It moves no id: the songs' SVG
boxes change, and the page MuseNote draws does not.

## Rules for this branch

- A patch is carried only when the change cannot be made outside the
  engine. Speed work and new features live in the app's own code, not
  here.
- At most about five patches of about 30 lines each. None may change the
  ids or the output of a seeded load on one thread — in practice, nothing
  in drawing (`view_*`), layout functors, or importer object construction.
  Six are carried since 2026-09-30 by the owner's decision: patch 6
  exposes a pitch only the MIDI functor computes, and patch 3 (upstream's
  own fix) drops at the 6.3.0 base move. Seven since 2026-10-11, again by
  the owner's decision: patch 7 stops two crashes on files a user can
  import. Nine since 2026-10-12, by the owner's decision: patches 8 and 9
  finish what patch 7 began. Patch 8 is in the importer; it removes an
  object after it was built, which leaves the order of construction, and
  so every other id, as it was.
  Twelve since 2026-10-12, by the owner's decision: patch 10 makes the
  Humdrum export hold the score (88 lines, well over the 30: eleven
  faults of one converter, none of them in drawing, layout or an
  importer), patch 11 puts a MusicXML octave line where it belongs, and
  patch 12 keeps two exceptions inside the engine. Patch 11 is in the
  importer: it removes an octave line that has no note, after it was
  built, and moves one to its own part; no score of the corpus has
  either, and no id of the corpus changed.
  Fourteen since 2026-10-12, by the owner's decision: patch 13 finishes
  the Humdrum export (91 lines, and the first to add members to a class
  of the engine), and patch 14 mends the engine's own expansion of
  repeats, which that export's files ran into and which any ABC, MEI or
  Humdrum file can. Patch 11 was amended after its review; an amendment
  is not counted as a patch. tb.9 (the same day, by the owner's
  decision) amends patches 11 to 14 after the review of tb.8 and adds
  none.
  Seventeen since 2026-10-13, by the owner's decision (the findings of
  the reviews of tb.9 are mended, and the count may pass fourteen):
  patch 15 reads ABC's repeats as ABC says, patch 16 does not follow an
  order of play that costs more than any score's, patch 17 passes over
  a clef for a staff the part does not have; tb.10 also amends patches
  10 to 14. Patch 15 is in an importer and changes what it builds for
  the ABC files it is about (a measure more at a `::`, a repeat start
  written where ABC means one): 8 of the 194 ABC files of the parity
  set, declared above, and no file of another format.
  Eighteen since 2026-10-13, by the owner's decision of 2026-10-12
  ("Sound now, page next"): patch 18 is no crash fix. It gives a
  MusicXML note with no accidental written the sound its file says,
  which only the importer can do. It is in the importer and changes
  pitches by design; it builds no object and removes none, and no id of
  a document of the corpus changed (on two pages a text the engine makes
  while it draws has another id: see the entry).
  Twenty-two since 2026-10-13, by the owner's decision of 2026-10-12
  ("Build it all"), under an exception to two rules at once: patches 19
  to 22 are features (the Humdrum export says the order a score is
  played in and holds its chord symbols), and they add 615 lines (171,
  115, 30 and 299) where a patch is to be about 30. They are separate
  patches, each with its own cases; patch 22 is the largest because it
  also holds what the review of the first build found in the converter
  (a staff or a beat that a file says wrongly, a hairpin beside a
  dynamic, a mark given by the note it starts on). Patch 21 is in an
  importer and changes what it builds for two kinds of Humdrum file,
  declared in its section: no file MuseNote wrote, and none of the
  parity set. Patch 19 is not shipped without patch 21. One limit is
  declared and pinned by a case, not mended: the chord symbols of a
  re-opened export do not follow a transposition.
  Twenty-three since 2026-10-14: patch 23 is a crash fix (text of a file
  was the format of a log message), of the kind this queue has carried
  since patch 7. It marks four functions in a header and changes the
  output of no score.
  Twenty-nine since 2026-10-14, by the owner's standing decision that
  the findings of a review are mended in the fork when the gates are
  clean, files that end the app first: patches 24 and 28 are crash fixes
  in two importers (24 also bounds one read of the text converter in
  `src/vrv.cpp`, which every format uses) and patch 29 is one in the
  MIDI writer (a meter whose unit is below one), patch 27 bounds the
  time of patch 16's ceiling, and patches 25 and 26 finish what patch 15
  began. Patches 24 to 26 are in an importer; patch 26 changes what it
  builds for an ABC `Z` with no number (an `<mRest>` for a
  `<multiRest>`, with the same id): 14 of the 194 ABC files of the
  parity set, declared above, and no file of another format. Patch 27
  adds a small class to `expansionmap.h`. tb.13 also amends patch 19:
  its export writes no order of play past the limit of patch 27 at its
  least (such an order may be cut short).
  Forty-nine since 2026-10-26, by the owner's decision of 2026-10-20
  ("go for all"; MuseNote's plan V3_2_0_13, its point 6: the count
  passes its budget again for faults a user's file meets): patches 30
  to 40 and 44 to 49 are crash, hang and overflow fixes for files a
  user can open, in the MEI, Humdrum, ABC and MusicXML readers, the
  Humdrum export, the timemap and the engine's fractions, and patches
  41 to 43 give a MusicXML score the order of play its file says. Patch
  39 is in generated code (libmei) and is carried again at a
  regeneration or a base move. Patches 41 to 43 are in an importer and
  change the order of play of 28 scores of the corpus by design, and
  patch 44 the timemap of one (Wave, put in time order): no object is
  built that was not, and no id moves. Patch 45 refuses the Humdrum
  export of neume notation, which held a clef and no note.
  Fifty since 2026-11-11, by the owner's decision of that day
  (MuseNote's plan V3_2_0_22: "choose the best that is not workaround
  that fix the root cause"): patch 50 is a feature, 379 lines where a
  patch is to be about 30, and it is in an importer. It finishes what
  patch 18 began: the page shows the sound the file gives. It sets
  attributes on objects the importer built, and builds and removes none:
  no id of the corpus moved. MuseSync's pages of MusicXML gain the signs
  too.
  Fifty-three since 2026-11-12, by the owner's decision of that day
  (MuseNote's plan V3_2_0_25, "go ahead with W17 and W18", with W19 and
  W20 folded in): patches 51 to 53 are in an importer and change what it
  writes for 31 scores of the corpus by design, so that each plays its
  file's ticks. Patch 51 builds every object as before and attaches two
  in the order their ends say; patches 52 and 53 rewrite after the
  import, keep the objects the import built, and delete only a gap's
  surplus spaces and grace rests: no id of the corpus moved. Patches 51
  and 52 were amended before the tag by what the gate found. Patch 52 is
  199 lines, a walk like patch 50's.
  Fifty-four since 2026-11-12, by the owner's decision of that day
  (MuseNote's plan V3_2_0_26, "MEI's rule everywhere"): patch 54 changes
  how the engine times nested tuplets (in `layerelement.cpp`, the first
  patch outside importers, exports and the MIDI path since patch 6), and
  the MusicXML and ABC importers with it. No score of the corpus is
  nested: no output of a MusicXML, MEI or Humdrum score changed, and no
  id of one. It changes what the ABC importer builds for tuplets (13 of
  the 194 ABC files of the parity set, their ids with them), declared in
  its section.
  Fifty-five since 2026-11-12, by the owner's decision of that day
  (MuseNote's plan V3_2_0_27): patch 55 adds two options, off by default,
  one in drawing (`view_page.cpp`: labels not drawn) and one in the MIDI
  export, and changes which white space the MEI reader takes off a text.
  With the options off no page, MEI, timemap or id of the corpus changed;
  92 MIDI files did, in the spaces of their lyric texts.
- Every patch lists its date, why, test input, output change and
  upstream status in this file.
- Tags `musenote-<base>-tb.<n>` mark exact shipped states. They are
  never moved or deleted.
- A move to a newer upstream release starts a new `musenote/<base>`
  branch from that release's tag and re-applies this series.
