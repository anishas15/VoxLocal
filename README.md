# VoxLocal

An offline prototype that aims to learn one person's slurred speech
and repeat their phrases clearly.

## How it works
1. Records a few examples of each phrase
2. Trims silence
3. Extracts MFCC features
4. Compares recordings using dynamic time warping
5. Speaks the closest phrase using the Windows voice

## Run it (Windows, g++)
Create a `recordings` folder, then record files named like `water_1.wav`.
Takes 1 to 3 are examples and take 4 is the test.

```
g++ record.cpp -o record.exe -lwinmm
.\record.exe
g++ -O2 match.cpp -o match.exe
.\match.exe
```

## Results so far
Both test recordings matched correctly, with 2 phrases from one speaker.
This is too small a test to measure accuracy.

## Limitations
- Not yet tested with people who have dysarthria
- Always picks the closest phrase, even for unknown ones
- Works on saved recordings, not live speech yet