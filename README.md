# 2 a.m.

Live at https://rrolfe.github.io/2am/ (GitHub Pages, `main`, root)

A relaxation page for the middle of the night. Pick a mood, and a dim full-screen video plays with an hour of matching sound that fades out on its own.

Plain HTML (`index.html`, plus `box.js` for the box breathing). No build step, no accounts, no tracking.

| Mood | Picture | Sound |
|---|---|---|
| Sleep | Fog moving through dark hills | A steady, dark blanket of noise with a quiet 174 Hz hum. No events |
| Relax | Low moon over the sea | Single ocean waves that build, break and draw back, 432 Hz |
| Chill | Drifting silk | Felt-piano notes over four slow chords, 528 Hz |
| Breathe | Rings that grow and shrink | Airy breath, rising for 4 and falling for 6, 396 Hz |
| Unwind | Rain on a window, city lights | Rain with roof patter, taps on the glass and drips, 285 Hz |
| Cozy | Low log fire in a brick hearth | Crackling wood over a low fire, 136.1 Hz |
| Focus | Box breathing, then the rain picture | Unwind's rain with a soft chime every 4 seconds for the first 200 seconds |

## Finished

- Seven moods, six original 60-second looping videos (portrait) and seven original one-hour sound files
- Phone-first picker and player: pause, brightness, black screen, full screen, back
- Brightness and last mood are remembered on the device
- Sound fades in at the start and out over the last 7 minutes; the fade is part of the file, so it does not depend on the page staying awake
- Box breathing in Focus: 4 in, 4 hold, 4 out, 4 hold, 12 rounds, then it becomes rain. The circle goes round the square and the light inside follows it like a tide
- Focus chimes are part of the sound file, so they carry on with the phone locked or eyes shut: two notes up for in, two notes down for out, one quieter note for each hold, a bell at the end
- The box follows the brightness slider, the black screen and the phone's reduced-motion setting
- Listed first on the "My sites" gallery page (rrolfe/Websites)
- Three rounds of review, with the fixes applied (see `reviews/`)
- Tested in Chrome at iPhone size, using the standard (H.264) videos

## Not finished

- **Not tested on a real iPhone.** Check these first: sound continuing after the phone locks, the Full screen button in Safari, Add to Home Screen, and the sharper HEVC videos iPhones will choose
- **Nobody has listened to the sound.** It was checked by measurement only (loudness, sudden rises, dropouts, how alike the moods are on a phone speaker). Breathe and Relax are the likeliest pair to still sound related
- **Landscape videos** not made. Sideways phones and desktops show a cropped portrait video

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

- `index.html`: the site. Moods are listed in `MOODS` at the top of the script
- `box.js`: draws the box breathing. `LEAD` in `index.html` must match the first chime in `sound/focus.m4a` (8 seconds)
- `video/`, `sound/`, `img/`: media, posters, icons, and the Averia Serif Libre font (SIL Open Font License, in `img/`)
- `source/`: C programs that make the media
  - Video: `gcc -O3 -march=native -ffast-math -fopenmp -o vid vid.c -lm`, `mkdir out`, then `bash enc.sh sleep 828 1792 p`
  - Sound: `gcc -O3 -march=native -ffast-math -o aud aud.c -lm`, then `bash full.sh sleep`
- `reviews/`: what the reviewers said, and the sound measurements

To run it locally: `python3 -m http.server`, then open http://localhost:8000
