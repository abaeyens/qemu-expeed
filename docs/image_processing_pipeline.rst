The Expeed 6 image processing pipeline
======================================

How an image from the sensor becomes a processed JPEG.

The Expeed 6 image processing pipeline consists of four blocks:

- The :doc:`front end <frontend>` (``FE``), which receives the raw image from the sensor,
  rudimentarily preprocesses it (downscale, digital gain) and writes it to RAM.
- The :ref:`SFLT <sflt>` block, which reads in a Bayer image from RAM
  and writes it back out downscaled into four separate RGBY color planes.
- The :doc:`MIPU <mipu>`, which reads both the Bayer and the RGB planes from RAM,
  applies various processing
  (debayering, color matrices, tone curves, noise reduction, sharpening etc.)
  and writes out into a processed YCbCr image
  as well as a processed Bayer image.
- The IIP, which reads the YCbCr image, applies lens undistortion
  and other scaling,
  and writes it out to the display buffer, statistics planes,
  and/or the JPEG or H.264 encoder.

The figure below illustrates this flow:

.. graphviz:: pipeline.dot
   :alt: Expeed 6 image processing pipeline:
         the sensor feeds the front end, the MIPU develops its raw frames into YCbCr images,
         which the IIP scales for the display and the JPEG and other encoders.
   :caption: Diagram source: :download:`pipeline.dot`.

Some comments:

- Interpolating out the AF pixels and suppressing AF banding
  gets done in-place in RAM on the Bayer written by the front end.
- In photo live view, the MIPU writes its YCbCr output straight into the IIP's input,
  bypassing RAM.
- The IIP has multiple simultaneous outputs.
  For example, when the Z 6II records 4K video,
  it simultaneously feeds the H.264 encoder at 3840x2160
  and the rear LCD at 1024x576.
- In photo live view, the SFLT block does not run, probably to reduce power consumption.
- The purpose of the SFLT block is unclear.
  Presumably, it plays a role in noise reduction and/or Active D-Lighting (ADL).
- The color processing isn't color managed like in a traditional desktop raw developer,
  instead it's up to the programmer to set the registers in a way that makes sense.

.. toctree::
   :hidden:

   frontend
   mipu

.. _sflt:

SFLT
----

Presumed full name: **Spatial FiLTer**

Compared to the frontend and MIPU, SFLT's register space is rather small.
On the Z 6II, the size of the red, green and blue planes is 1516x1010
(downscale factor 1/4) and that of the luma plane is 758x505 (factor 1/8).

Currently not emulated because it's not clear how the MIPU should use its output.
