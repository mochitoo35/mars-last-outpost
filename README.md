# Mars: Last Outpost

A text adventure for the NUCLEO-L476RG. Explore a storm-damaged Mars outpost, manage oxygen and supplies, and restore contact with Earth.

## What you need

- NUCLEO-L476RG board and a USB data cable
- System Workbench for STM32
- Tabby or another serial terminal

## Run the game

1. Clone this repository or download and extract it as a ZIP.
2. In System Workbench, choose **File > Import > General > Existing Projects into Workspace**. Select the extracted or cloned folder as the root directory and import **MarsLastOutpost**.
3. Connect the board through its ST-LINK USB port. Build the project, start **Debug** to program the board, and click **Resume** if execution is paused.
4. Open the **ST-LINK Virtual COM Port** in your serial terminal at **115200 baud**, **8 data bits**, **no parity**, **1 stop bit**, and **no flow control**. If the menu has already printed, press the board reset button with the terminal connected.
5. Choose **New Game**. Type a numbered option or command and press Enter. Use **M** for the map, **I** for inventory, and **A** for A.R.I.A. hints.

**Continue** resumes the active mission in RAM. Resetting the board clears the run.
