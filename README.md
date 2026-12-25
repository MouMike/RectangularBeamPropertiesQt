# Rectangular Beam Properties (Qt)

A Qt Widgets interface for the beam calculations. Enter each value in its own field and choose a support type. The chart area stays blank until **Calculate** is clicked.

- **Load From File** opens a `.txt` file with the ten values in the original console app order: depth, width, length, point load, point-load location, distributed load, torsion, torsion location, support (`s` or `f`), and self weight. It fills the fields; click **Calculate** to update the diagrams.
- **Calculate** saves the current values to `inputFile.txt` beside the application and plots bending moment, shear, and torsion.
- **Reset** clears the fields and plotted results.

Open `RectangularBeamProperties.pro` in Qt Creator with a Qt kit to build the application.

The supplied structural engineer image is embedded as the window background through the Qt resource file.

The display box now shows a live cross-section and longitudinal view while values are entered. Positive point and distributed loads point downward; negative loads point upward. Editing inputs after calculation returns the display to the live beam views until Calculate is pressed again.

Each result plot now includes a horizontal position axis. Use **Zoom +** and **Zoom −** or the mouse wheel over the display box to zoom the drawings.

Choosing **Fixed** now updates both the longitudinal-view title and the end-support symbols immediately. Source comments document the calculation model, UI wiring, drawing rules, input validation, text-file format, and zoom behavior.
