# Third-party licences: Acid Line

## Open303

- Source: https://github.com/RobinSchmidt/Open303 (commit 313bf0d9ade7c1dcb6b3a74f5ea1780a29d70074), folder Source/DSPCode
- Copied to: src/open303/
- Changes for this plugin:
  - rosic_Open303.h: the note list was a std::list, which allocates memory on
    every note-on inside the audio callback. It was replaced by a fixed-size list
    (FixedNoteList) with the same behaviour.
  - GlobalFunctions.h: the function exp10 was renamed rosic_exp10, because the
    C library on the MPC (glibc) already declares exp10.
- Not copied: Source/VSTPlugIn (it depends on Steinberg's VST SDK).

The Open303 source code is released under the terms of the MIT license:

The MIT License

Copyright (c) 2009 Robin Schmidt (www.rs-met.com)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

## fft4g.c (Ooura's FFT package), used by Open303

- File: src/open303/fft4g.c, as shipped with Open303

Copyright Takuya OOURA, 1996-2001

You may use, copy, modify and distribute this code for any purpose (include
commercial use) and without fee. Please refer to this package when you modify
this code.

(The file fft4g.c itself carries no notice; these terms are from the author's
package page, https://www.kurims.kyoto-u.ac.jp/~ooura/fft.html .)
