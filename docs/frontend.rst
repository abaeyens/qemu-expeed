Front End (FE)
==============

The front end applies digital gain (``DGAIN``) to the sensor readings
after which it splits in two output lines, "A" and "B".
Concerning the gain, Nikon's modus operandi is that this gain is set such
that the raw image coming out of the front end has the brightness
expectable for the ISO the photographer set,
and that the resulting Bayer data does not require further gain
before being stored as a NEF file.
For low ISOs, this means gains slightly over 1.0
(to compensate for that the sensor's analog gain cannot be set to exactly the ISO value)
and for high ISOs, ``DGAIN`` rises significantly
because the sensor's analog gain is insufficient to reach those.
The ``DGAIN`` register has four values,
which probably apply on a per-sensel basis.

The Nikon firmware programs line A for stills and live view zoom
and line B for live view and video.
However, register shape suggests that the two output lines are actually rather similar.
Line A can apply a vertical crop.
Line B can downscale Bayer images with factors 2/3 and 3/4,
which the Z 6II respectively uses in full frame 4K recording (6K -> 4K)
and photo live view (2020x1342 -> 1514x1006).
The frontend is capable of lossy 2:1 DPCM compression (6 bit/pixel),
which the Z 6II relies on in live view.

Flow block diagram:

.. graphviz:: fe.dot
   :alt: Front end block diagram,
         showing application of digital gain with black level compensation
         and the two output lines A and B, as well as cropping and scaling blocks.
   :caption: Diagram source: :download:`fe.dot`.

See also :source:`qemu/fe_regs.h`,
which lists all reverse-engineered front end registers.

Comments:

- The downscale quality is good, suggesting it's bilinear
  rather than simple pixel skipping.
- The reason behind the DPCM compression is not fully clear.
  It certainly isn't a computational limit,
  because in video mode this same pipeline runs 4K60.
  Power consumption may play a role, as DPCM reduces RAM bandwidth usage.
- The output has four DMAs.
