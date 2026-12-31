"""What is heard when something happens: each a few notes on the voices of the chip (chip.py)."""

from chip import metal, noise, pulse, triangle, voice

HOLLOW, FULL, THIN = pulse(50), pulse(25), pulse(12)

EFFECTS = {
    # Blows and what breaks: noise that starts bright, with a knock under it.
    "hit": [voice(noise, "A9*2@15 E9*2@14 A8*7@13>0"), voice(HOLLOW, "A3~A2*6@11>0")],
    "hurt": [voice(FULL, "A4~A3*16@13>5"), voice(FULL, "Bb4~Bb3*16@13>5"), voice(noise, "A8*2@13 A7*10@9>0")],
    "miss": [voice(noise, "A7*2@3 E8*2@6 A8*3@8 E9*6@6>0")],
    "kill": [voice(HOLLOW, "E4~A3*22@13>0"), voice(noise, "A8*3@15>12 A7*6@13>9 A6*16@11>0")],
    "break": [voice(noise, "A9*2@15>10 E8*2@12 A8*2@14>8 E8*2@11>7 A7*9@9>0"), voice(triangle, "A3~A1*6@13>0")],
    "shatter": [voice(noise, "A9*2@15 E9*3@13>7 A9*2@10 E9*8@8>0"), voice(THIN, "A7*2@10 E7*2@9 G7*2@9 D7*2@8 A7*3@7 E7*6@5>0")],
    "explode": [voice(noise, "A8*3@15 A7*6@15 E7*8@15>12 A6*42@11>0"), voice(triangle, "A3~A1*14@15>6")],
    "fire": [voice(noise, "A6*2@5 C7*2@8 E7*3@12 G7*3@13 E7*4@11 D7*4@9 A6*8@8>0")],
    "splash": [voice(noise, "A9*2@10 E9*2@12 A8*5@9>0"), voice(HOLLOW, "-*5 E5~A5*4@10>3 -*1 A5~D6*3@7>0")],
    # A foot goes into the mud, and the mud lets go of it.
    "squelch": [voice(noise, "E9*2@11 A8*3@11>4 -*2 A8*2@7 A9*3@9>0"), voice(HOLLOW, "D5~A4*4@7>3 -*3 A4~G5*4@7>0")],
    # The hero's own, when little life is left: one beat.
    "heart": [voice(HOLLOW, "A3~A2*6@15>5 -*6 A3~A2*7@11>2"), voice(noise, "A7*3@12>4 -*9 A7*3@9>2")],
    # Something moves in the grass, many legs scrape in the rock, and a snake warns.
    "rustle": [voice(noise, "A8*2@7>3 -*2 C9*3@11>3 -*1 A8*2@8>3 -*2 C9*5@10>0")],
    "scratch": [voice(noise, "E9*2@12>5 A8*1@6 -*1 D9*2@11>5 A8*1@6 -*1 E9*2@10>4 G8*2@6 -*1 A8*4@8>0")],
    "hiss": [voice(noise, "A8*3@3>8 D9*8@9>12 C9*3@12>9 D9*17@12>0")],
    # Three times, bone on stone, as far apart as the hand of the one who knocks takes.
    "knock": [
        voice(HOLLOW, "E5~A4*4@14>4 -*11 E5~A4*4@14>4 -*11 E5~A4*7@15>0"),
        voice(noise, "A9*1@14 E9*2@11>5 -*12 A9*1@14 E9*2@11>5 -*12 A9*1@15 E9*2@12>7 A8*4@6>0"),
    ],
    # What flies.
    "throw": [voice(noise, "A8*2@4 C9*2@6 A9*2@8 E9*7@6>0")],
    "shoot": [voice(FULL, "E5~A4*3@14>9 A4*8@8>0"), voice(noise, "A9*2@13 E9*9@8>0")],
    "zap": [voice(FULL, "A5~E6*4@9>13 E6~A5*28@13>0"), voice(metal, "A4*4@5>9 E4*28@9>0")],
    "fall": [voice(HOLLOW, "A5~A3*48@11>5"), voice(noise, "-*48 A6*9@15>0"), voice(triangle, "-*48 A2~A1*9@15>0")],
    "teleport": [voice(FULL, "A5*3@7 D6*3@9 E6*3@11 G6*3 A6*21@12>0"), voice(noise, "A7~A8*15@3>8 A8*14@7>0")],
    # Doors, traps and warnings.
    "door": [voice(noise, "A9*2@13>6 -*2 A8*3@6 C9*3@7 E8*3@6>3 -*1 A8*2@13 A7*8@13>0"), voice(triangle, "-*14 A3~A2*6@12>0")],
    "unlock": [voice(metal, "A5*2@10>4 -*3 E6*2@12>5"), voice(FULL, "-*9 E6*4@10 A6*14@11>0")],
    "trap": [voice(metal, "Bb5*2@14>8"), voice(noise, "-*4 A9*3@13 E9*9@11>0")],
    # Iron jaws are drawn apart, tooth by tooth, until the catch holds them.
    "snare": [voice(metal, "E5*2@11>4 -*3 G5*2@12>4 -*3 A5*2@13>4 -*4 D6*4@15>4"), voice(noise, "A9*1@6 -*4 A9*1@7 -*4 A9*1@8 -*5 A9*2@10 E9*5@6>0")],
    "alarm": [voice(FULL, "E6*6@13 Bb5*6@13 E6*6@13 Bb5*6@13 E6*6@13 Bb5*6@13 E6*12@13>0"), voice(FULL, "A5*36@10 A5*12@10>0")],
    "notice": [voice(FULL, "E5*4@11 Bb5*12@13>0"), voice(FULL, "-*4 A5*12@11>0")],
    "howl": [voice(HOLLOW, "A4~D5*9@5>12 D5*16@12 D5~A4*15@11>0", wobble=0.012)],
    "roar": [
        voice(FULL, "A3~E4*7@8>15 E4~D4*20@15 D4~A3*27@14>0", wobble=0.03),
        voice(FULL, "Bb3~E4*7@6>12 E4~D4*20@12 D4~Bb3*27@12>0"),
        voice(noise, "A7~E8*7@6>14 E8~A7*20@14>12 A7~A6*27@12>0"),
    ],
    # Three dogs with one breath, each a bark, the last the deepest.
    "bay": [
        voice(FULL, "A3~E4*3@10>15 E4~A3*7@15>3 -*4 G3~D4*3@10>15 D4~G3*7@15>3 -*4 E3~A3*3@11>15 A3~D3*14@15>0", wobble=0.03),
        voice(HOLLOW, "D4~A4*3@7>12 A4~D4*7@12>2 -*4 D4~G4*3@7>12 G4~D4*7@12>2 -*4 A3~E4*3@8>12 E4~G3*14@12>0", wobble=0.03),
        voice(noise, "A8*3@8>14 A8~A7*7@13>3 -*4 A8*3@8>14 A8~A7*7@13>3 -*4 G8*3@8>14 G8~G7*14@13>0"),
    ],
    # Shrill, and rough all the way: up at once, held, and down as the breath gives out.
    "scream": [
        voice(THIN, "E5~E6*4@9>15 E6*16@15 E6~A5*24@14>0", wobble=0.035),
        voice(FULL, "D5~Bb5*4@8>13 Bb5*16@13 Bb5~E5*24@12>0", wobble=0.035),
        voice(noise, "A8*4@2>5 A8*16@4 A8~A7*24@4>0"),
    ],
    # Two hoarse voices by turns, and wings.
    "caw": [
        voice(THIN, "D5~E5*3@9>14 E5~A4*9@14>7 -*7 D5~E5*3@9>13 E5~A4*10@13>0", wobble=0.04),
        voice(FULL, "-*10 A4~D5*3@6>11 D5~G4*9@11>5 -*7 A4~D5*3@5>9 D5~G4*12@9>0", wobble=0.04),
        voice(noise, "A8*3@7>11 A8~A7*7@10>3 E9*3@8>1 A8*3@6>9 E9*3@8>1 A8*3@7>10 E9*3@7>1 A8*3@6>8 E9*3@6>1 -*2 E9*3@5>1 -*2 E9*3@4>0"),
    ],
    # The stairs: down, step by step.
    "stairs": [voice(HOLLOW, "A5*8@12>4 G5*8@12>4 E5*8@12>4 D5*8@12>4 A4*18@12>0"), voice(noise, "E8*2@8>4 -*6 E8*2@8>4 -*6 E8*2@8>4 -*6 E8*2@8>4 -*6 A7*5@9>0")],
    # What the pack holds.
    "drink": [voice(HOLLOW, "A4~D5*4@12>6 -*3 A4~D5*4@12>6 -*3 A4~E5*8@12>0")],
    "eat": [voice(noise, "A8*2@11>4 A7*3@8>0 -*4 A8*2@10>3 A7*3@7>0 -*4 E8*2@9>3 A7*5@6>0")],
    "read": [voice(noise, "A9*3@2>5 E9*5@5>0"), voice(THIN, "-*3 A5*3@6 C6*3@7 D6*3@8 E6*3@8 G6*3@8 A6*12@8>0")],
    "pod": [voice(noise, "A9*2@13>8 A8*7@9>0"), voice(HOLLOW, "-*1 A4~D5*8@11>0")],
    # What is good: clean tones that rise.
    "pickup": [voice(FULL, "E6*4@12>10 A6*16@13>0")],
    "found": voice(FULL, "A5*4@10 E6*4@11 A6*14@12>0").echo(8, 0.4),
    "heal": voice(THIN, "A5*3@8 C6*3@9 E6*3@10 G6*3@11 A6*3@11 C7*14@11>0").echo(6, 0.4) + [voice(triangle, "A4*12@10 E5*12@10>0")],
    "life": voice(FULL, "A4*4@9 C5*4@9 E5*4@10 A5*4@10 C6*4@11 E6*4@11 A6*24@12>0").echo(8, 0.45) + [voice(triangle, "A3*12@12 E4*12@12 A4*20@12>0")],
    "learn": voice(FULL, "A5*6@11>9 C6*2@11 D6*4@11 E6*22@12>0").echo(8, 0.4) + [voice(triangle, "A4*8@11 G4*4@11 C5*22@11>0")],
    "deed": voice(FULL, "C6*4@11 D6*4@11 E6*4@11 G6*4@11 C7*26@12>0").echo(8, 0.45) + [voice(triangle, "C4*8@13 G4*8@13 C5*26@12>0")],
    # The end: the theme backwards and down, or up and out.
    "death": [
        voice(FULL, "C5*12@13>9 Bb4*12@12>8 A4*8@12 A4~A3*46@13>0"),
        voice(FULL, "E4*12@9 D4*12@9 Bb4*8@11 Bb4~Bb3*46@12>0"),
        voice(noise, "A8*3@14>8 A6*21@6>3 A7*4@13>9 A6*50@10>0"),
    ],
    "win": [
        voice(FULL, "C6*6@11 D6*2@11 E6*8@12 G6*8@12 C7*34@13>0"),
        voice(FULL, "G5*6@8 A5*2@8 C6*8@8 D6*8@8 G6*34@8>0"),
        voice(triangle, "C4*8@15 E4*8@15 G4*8@15 C4*34@15>4"),
    ],
}  # fmt: skip
