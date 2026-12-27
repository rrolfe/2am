# 2 a.m.

A relaxation page for the middle of the night. Pick a mood, and a dim full-screen video plays with an hour of matching sound that fades out on its own.

Plain HTML in one file (`index.html`). No build step, no accounts, no tracking.

| Mood | Picture | Sound |
|---|---|---|
| Sleep | Fog moving through dark hills | Deep hum, 174 Hz, with soft low noise |
| Relax | Low moon over the sea | Slow waves, 432 Hz |
| Chill | Drifting silk | Slow chords and soft plucked notes, 528 Hz |
| Breathe | Rings that grow and shrink | Sound that swells with the breath (in 4, out 6), 396 Hz |
| Unwind | Rain on a window, city lights | Rain, 285 Hz |
| Cozy | Low fire | Fire and crackle, 136.1 Hz |
| Focus | Box breathing, then the rain picture | Same rain as Unwind |

## Finished

- Seven moods, six original 60-second looping videos (portrait) and six original one-hour sound files
- Phone-first picker and player: pause, brightness, black screen, full screen, back
- Brightness and last mood are remembered on the device
- Sound fades in at the start and out over the last 7 minutes; the fade is part of the file, so it does not depend on the page staying awake
- Box breathing in Focus: 4 in, 4 hold, 4 out, 4 hold, 12 rounds, then it becomes rain
- One round of review, with the main fixes applied (see Decisions)
- Tested in Chrome at iPhone size, using the standard (H.264) videos

## Not finished

- **Not tested on a real iPhone.** Check these first: sound continuing after the phone locks, the Full screen button in Safari, Add to Home Screen, and the sharper HEVC videos iPhones will choose
- **Nobody has listened to the sound.** It was checked by measurement only (loudness, sudden rises, dropouts)
- **Second review round not done.** The plan was to send the changes back to the same three reviewers
- **Cozy's fire** still has tall flames over cracked ground; a reviewer said it looks more like lava than a low fire. Needs a re-render
- **Landscape videos** not made. Sideways phones and desktops show a cropped portrait video
- **Not on the "My sites" gallery page**, because existing repositories were left alone
- **GitHub Pages** may still need switching on: Settings, Pages, Deploy from a branch, `main`, `/ (root)`

## Decisions

- **Warm and dim.** Black background, amber text, almost no blue. Brightness starts at 60%
- **The picture fades to black after 10 minutes; the sound carries on.** All three reviewers asked for this. A tap brings it back. Change `PICTURE_MIN` near the top of the script (0 = never)
- **No minutes-left display**, because watching the clock makes it harder to fall back asleep
- **Hz numbers are in the player, not the picker.** They are a matter of taste; there is no good evidence that particular frequencies have special effects
- **Breathe stays at in 4, out 6 for night.** Box breathing is separate, as Focus, because the holds suit steadiness more than dozing off. It shows a short safety line
- **Real one-hour files, not a short loop**, so there is no seam and playback has the best chance of surviving a locked phone
- **Everything is generated from code**, so there are no stock footage or music licences to track
- **Two versions of each video.** `*-hevc.mp4` (10-bit, smooth dark gradients) is tried first, `*.mp4` works everywhere

The reviewers were AI agents given a role (psychology and hypnotherapy, night sleep, a skeptical 50-year-old dad). They judged stills, code and measurements; they could not hear the sound. This is not medical advice.

## Files

- `index.html`: the whole site. Moods are listed in `MOODS` at the top of the script
- `video/`, `sound/`, `img/`: media, posters, icons, and the Averia Serif Libre font (SIL Open Font License, in `img/`)
- `source/`: C programs that make the media
  - Video: `gcc -O3 -march=native -ffast-math -fopenmp -o vid vid.c -lm`, `mkdir out`, then `bash enc.sh sleep 828 1792 p`
  - Sound: `gcc -O3 -march=native -ffast-math -o aud aud.c -lm`, then `bash full.sh sleep`
- `reviews/`: what the reviewers said, and the sound measurements

To run it locally: `python3 -m http.server`, then open http://localhost:8000
