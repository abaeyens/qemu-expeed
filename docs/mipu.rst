MIPU
====

Presumed full name: **Milbeaut Image Processing Unit**

The MIPU takes a raw Bayer frame and develops it into a YCbCr frame
as well as a processed Bayer frame (which Nikon creates the NEF from).
It is a fairly powerful fixed function ISP.
The MIPU has two identical channels with identical register layout
(channel 0 at ``0x20380000``, GIC SPI 67, and channel 1 at ``0x203c0000``, GIC SPI 68).
The Nikon firmware uses the former for live view and video, and the latter for stills.

MIPU's overall data flow block diagram:

.. graphviz:: mipu.dot
   :alt: MIPU block diagram,
         the raw input passes input decode, noise reduction, black level and white balance,
         and CA correction on the Bayer images, then demosaic (Bayer to RGB),
         followed by color and tone, a second time noise reduction (this time in YCbCr space),
         sharpening, and a final output crop.
   :caption: Diagram source: :download:`mipu.dot`.

Section :ref:`processing-stages` covers all of the processing stages (= blocks)
that have been reverse-engineered.
See also :source:`qemu/mipu_regs.h`,
which lists all reverse-engineered MIPU registers.
The register offsets are relative to their channel base.

Some observations on the Z 6II:

- The MIPU takes as input bit depths 12 and 14 and outputs 8 and 12.
  (12-bit is used when outputting 10-bit over HDMI.)
- The highest output resolution observed in 12-bit is 3626 x 2038.

Current block reverse engineering status (-- = no, ● = ok, ●● = good):

=============================  ======
Block name                     Status
=============================  ======
input decode                   ●
noise reduction                --
black level, white balance     ●●
demosaic, lateral CA           --
color and tone                 ●
noise reduction, sharpening    --
crop                           ●
=============================  ======


Job modes
~~~~~~~~~

The firmware programs a job by writing the channel's registers,
then starts it by writing 1 to ``START``.
The MIPU has two job modes:

1. As one-shot, this job develops one frame and raises an interrupt when finished.
   The firmware uses this for developing stills as well as zoomed live view.
2. As stream, started once and then develops every frame the sensor delivers.
   Live view and movie recording run as streams.
   Some registers (for example ``RGGB_GAIN_*``) can be adjusted while streaming.

Bit 1 of ``IN_MODE`` probably selects between these two modes.
Concerning stream mode, the full control space isn't clear yet.

.. _processing-stages:

Processing stages
~~~~~~~~~~~~~~~~~

The frame passes these stages, in this order as far as known:

#. **Input decode**
   ``RAW_FMT`` selects the input format (6-bit DPCM, packed 12-bit or packed 14-bit).
   For 6-bit DPCM, the 256-entry table (``LV_DECOMPAND``) brings it back to 14-bit linear.
   (Counterpart of the frontend's ``COMPAND``.)
   Block diagram:

   .. graphviz:: mipu_decode.dot
      :alt: MIPU input decode:
            the raw input is DPCM-decoded and decompanded, or read from packed 12 or 14-bits,
            and the switch RAW_FMT selects which of the three.
      :caption: Input decode.
                Diagram source: :download:`mipu_decode.dot`.

#. **Bayer noise reduction**
   Exact processing unclear,
   judging from a comparison between the raw frontend output and the saved NEF
   this is some kind of dynamic hot pixel suppression.

#. **Black level and white balance**
   For each Bayer sensel, an offset before the gain (``RGGB_IN_OFFSET_*``),
   the gain itself (``RGGB_GAIN_*``) and an offset after it (``RGGB_OUT_OFFSET_*``).
   Block diagram:

   .. graphviz:: mipu_wb.dot
      :alt: MIPU black level and white balance:
            the offset RGGB_IN_OFFSET is added, the gain RGGB_GAIN applied,
            and then offset RGGB_OUT_OFFSET added.
      :caption: Black level and white balance.
                Diagram source: :download:`mipu_wb.dot`.

#. **Demosaic**, probably with correction of lateral chromatic aberration.
#. **Color and tone**
   This block is responsible for applying most of the look, what Nikon calls *Picture Controls*.
   It starts with an RGB primary transform (3x3 matrix ``CMAT_*``),
   then applies per-channel tone curves (``TONE_LUT_*``),
   subsequently converts the RGB to YCbCr (3x3 matrix ``RGB2YCC_MAT_*``),
   and then applies gain curves on luma and chroma as a function of luma
   (``Y2Y_GAIN_TABLE_*`` and ``Y2C_GAIN_TABLE_*``).
   Each gain table has two entries (A and B) and ``Y2X_GAIN_TABLE_WEIGHT_*`` weights them.
   There's also some further minor color processing that's still to be reverse engineered.
   Block diagram:

   .. graphviz:: mipu_tone.dot
      :alt: MIPU color and tone:
            the RGB primary matrix CMAT, the tone curves TONE_LUT,
            the RGB to YCC matrix and the luma-dependent gains.
      :caption: Color and tone.
                Diagram source: :download:`mipu_tone.dot`.

   and a diagram of the rightmost block "luma-dependent gains":

   .. graphviz:: mipu_gains.dot
      :alt: MIPU luma gain tables, based on luma looks up a gain and then multiplies
            the channel of interest (luma or chroma) with that value.
      :caption: The luma-dependent gains.
                Diagram source: :download:`mipu_gains.dot`.

   Comments:

   - There's no further gamma correction after the luma-dependent gains.
   - In the Nikon firmware, ``CMAT_*`` converts from the sensor's primaries to about linear sRGB,
     so ``TONE_LUT_*`` gets applied in that color space,
     and ``RGB2YCC_MAT_*`` looks like the classic RGB to YCC matrix.
     It's probably possible to use another matrix pair
     to apply the RGB curves in a wider color space, for example ProPhoto RGB.
   - For the luma-dependent gains, not sure whether the luma lookup value for chroma
     is after (as drawn above) or before ``Y2Y_GAIN_TABLE_*`` gets applied.
   - Possibly, local adjustments such as Nikon's Active D-Lighting (ADL)
     get applied as part of the gain table.

#. **Noise reduction and sharpening**
   Extensive processing with many registers.
   Their values depend strongly on the set ISO value.
#. **Crop and output**
   Always crops to slightly smaller than the Bayer input size.
