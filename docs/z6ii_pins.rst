Z 6II pin assignments
=====================

Observed pin assignments of the master Expeed on a Z 6II.
A question mark ("?") marks an unsure guess.
Concerning "pull", "U" and "D" respectively mark pull-up and pull-down.
EXIU = external interrupt controller.

Related to buttons, it was observed that their inputs listed here do not respond
when simply listening to these GPIO ports without the Nikon firmware running.
Probably, the Nikon firmware configures something to make those inputs operational.

Port 2 (:addr:`0x04282008`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 8-15
     - O
     - D
     -
     - rear display
     - bits 0-7 (blue) of the 24-bit parallel RGB bus

Port 3 (:addr:`0x0428200c`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 0-7
     - O
     - D
     -
     - rear display
     - bits 8-15 (green) of the 24-bit parallel RGB bus
   * - 8-15
     - O
     - D
     -
     - rear display
     - bits 16-23 (red) of the 24-bit parallel RGB bus

Port 4 (:addr:`0x04282010`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 0
     - O
     - U
     -
     - rear display
     - picture bus VSYNC
   * - 1
     - O
     - U
     -
     - rear display
     - picture bus HSYNC
   * - 2
     - O
     - D
     -
     - rear display
     - picture bus DE
   * - 3
     - O
     - D
     -
     - rear display
     - picture bus pixel clock
   * - 4
     - O
     - –
     -
     - rear display
     - low = reset panel
   * - 5
     - O
     - U
     -
     - rear display
     - SPI panel controller clock, high when idle [#fp4b5]_
   * - 6
     - I
     - D
     -
     - rear display
     - SPI data from panel controller
   * - 7
     - O
     - D
     -
     - rear display
     - SPI data to panel controller
   * - 8
     - O
     - U
     -
     - rear display
     - SPI panel controller chip select [#fp4b8]_

.. rubric:: Footnotes

.. [#fp4b5] SPI on serial port 9.
.. [#fp4b8] low for each written word, and when reading remains low through the answer.

Port 5 (:addr:`0x04282014`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 7
     - I
     - D
     - 0
     - handshake
     - answer to the request from port 6 bit 8 [#fp5b7]_
   * - 9
     - I
     - D
     - 2
     - Ex MCU link
     - high = Ex MCU ready to receive [#fp5b9]_
   * - 10
     - I
     - D
     - 3
     - Ex MCU link
     - high = Ex MCU has a reply to send
   * - 11
     - I
     - D
     - 4
     - buttons
     - high = shutter button half-press (S1)
   * - 12
     - I
     - D
     - 5
     - buttons
     - high = shutter button full press (S2)
   * - 13
     - I
     - D
     - 6
     - buttons
     - high = AF-ON pressed
   * - 14
     - I
     - –
     - 7
     - card
     - low = SD card inserted

.. rubric:: Footnotes

.. [#fp5b7] Unknown which hardware this handshake is with.
.. [#fp5b9] ... and the Ex MCU marks successful receipt with a high-to-low edge.

Port 6 (:addr:`0x04282018`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 2
     - I
     - –
     - 11 ?
     - rear display
     - high = rear monitor tilted out
   * - 3
     - I
     - –
     - 12
     - DualEngine link
     - handshake from the slave Expeed
   * - 5
     - I
     - –
     -
     - eye sensor
     - low = sensor sees reflection
   * - 8
     - O
     - –
     -
     - handshake
     - request, answer arrives on port 5 bit 7
   * - 15
     - I
     - D
     -
     - Ex MCU link
     - low = Ex MCU asks to send again

Port 7 (:addr:`0x0428201c`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 9
     - I
     - U
     -
     - boot
     - high = load ``SAPP*.BIN`` (see :doc:`flash_layout`)
   * - 12
     - I
     - –
     -
     - XQD slot
     - something related to slot power-up
   * - 14
     - O
     - –
     -
     - XQD slot
     - supply enable ?

Port 8 (:addr:`0x04282020`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 9
     - O
     - –
     -
     - card
     - card access LED (high = lit)
   * - 11
     - O
     - –
     -
     - rear display
     - panel bias supply, enable 1 (raised first) ?
   * - 12
     - O
     - –
     -
     - rear display
     - panel bias supply, enable 2 (raised second) ?

Port 9 (:addr:`0x04282024`)
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 8
     - I
     - U
     -
     - audio
     - low = headphone plug inserted in jack
   * - 9
     - I
     - U
     -
     - audio
     - low = microphone plug inserted in jack

Port 10 (:addr:`0x04282028`)
----------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 2
     - I
     - –
     -
     - XQD slot
     - low = power good ?
   * - 4
     - O
     - –
     -
     - XQD slot
     - card PCIe reset (PERST#) ?
   * - 5
     - O
     - –
     -
     - image sensor
     - sensor exposure input (low = expose) ?
   * - 9
     - O
     - –
     -
     - XQD slot
     - supply enable ?
   * - 12
     - I
     - –
     -
     - image sensor
     - low = mode change successful ?

Port 11 (:addr:`0x0428202c`)
----------------------------

.. list-table::
   :header-rows: 1
   :widths: 6 5 5 7 15 62

   * - bit
     - I/O
     - pull
     - EXIU
     - category
     - function
   * - 1
     - O
     - –
     -
     - VR link
     - serial link chip select
