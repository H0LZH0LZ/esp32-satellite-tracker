# Herkunft

Aus [Hopperpop/Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library) (MIT, Commit `7c82d31`), Rechenkern von David Vallado.
Übernommen sind nur `sgp4unit`, `sgp4io`, `sgp4ext` und `sgp4coord`. Überflugsuche und Sichtbarkeit stehen
in `../orbit.cpp`, weil die Vorhersage der Bibliothek die Anzeige anhalten würde und kein Sichtbarkeitsfenster liefert.

## Korrekturen gegenüber dem Original

Beide Fehler hat der Vergleich mit Vallados Prüfdaten gezeigt (`tests/run.sh`):

| Datei | Fehler | Folge |
|---|---|---|
| `sgp4io.cpp` | Mittlere Bewegung um eine Spalte versetzt gelesen, die letzten zwei Stellen fehlten | bis 1,2 km Abweichung (ohne den Sonderfall 20413) |
| `sgp4unit.cpp` | `floatmod()` statt `fmod()`, dadurch falsches Vorzeichen bei negativen Winkeln | bis 1 km bei hohen Bahnen mit kleiner Neigung |

Danach weicht die Rechnung in keinem der 667 Prüfpunkte um mehr als einen Millimeter ab.
