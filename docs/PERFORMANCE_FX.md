# Spielbare Effekte

Im Plugin öffnet **FX / PLAY** vier XY-Flächen. Ziehen verändert beide Achsen. Ein Doppelklick setzt den Effektanteil auf null. Die Kurven skizzieren die jeweilige Einstellung. Leuchtstärke und Ringwachstum folgen dem gemessenen DSP-Pegel.

| Fläche | Horizontal | Vertikal |
| --- | --- | --- |
| TRI-SAW | Tonhöhe bezogene Grenzfrequenz des subtrahierten Tiefpasses | Anteil der verzerrten Signalform |
| ECHO | Delay-Zeit relativ zum Beat | Send, Feedback und Return |
| CHORUS | Modulationsrate und -tiefe | Chorus-Anteil |
| SPACE | Dämpfung und Rückkopplung der Feder oder des diffusen Raums | Reverb-Anteil |

**TRI-SAW** läuft innerhalb des vierfach oversampelten Stimmenpfads. Ein geclippter Zweig wird mit seiner invertierten, tiefpassgefilterten Kopie gemischt. Der trockene Stimmenpfad gibt dem Grundton eine Untergrenze. Der separate Decay regelt, wie schnell die Färbung vom Anschlag auf ihren Sustain-Anteil fällt. Die Klangfarben im Preset **House Tri-Saw** sind ein Ausgangspunkt für den pegelangepassten Vergleich mit Drive.

**NOTE ECHO** ersetzt bei Bedarf die Pitch-Geste des Ribbons. Halte eine Note und wische seitwärts. Drei interne Sechzehntel-Echos laufen auf- oder abwärts durch die gewählte Skala. Bei BEND dient Moll als Skala für die Echos. Ein zusätzlicher interner Stimmenpfad lässt die Originalnote stehen und triggert Filter und Amp für jede Wiederholung neu. Im laufenden Host beginnt die Folge am nächsten Sechzehntel. In Standalone beginnt sie nach einer Sechzehntel. Die Färbung ist in **Spring Steps** direkt spielbar.

**STRIKE** schaltet auf SPRING und regt die Feder mit einem kurzen Impuls an. Bei sehr kleinem Reverb-Anteil hebt der Button den Mix auf 30 % an.

## Quellen und Umsetzung

- Holters und Parker, *A Combined Model for a Bucket Brigade Device and its Input and Output Filters*, DAFx 2018. Die Delay-Zeit beeinflusst hier die Bandbreite in der Rückkopplung. Der Chorus nutzt kurze gegenläufig modulierte Taps und einen bassbereinigten Return. Beide nutzen interpolierte Puffer als erste Annäherung. Das Paper modelliert zusätzlich die variable Clock und die umgebenden Schaltungsfilter. [Paper](https://www.hsu-hh.de/ant/wp-content/uploads/sites/699/2018/09/Holters-Parker-2018-A-Combined-Model-for-a-Bucket-Brigade-Device-and-its-Input-and-Output-Filters.pdf)
- Parker, *Efficient Dispersion Generation Structures for Spring Reverb Emulation*, 2011. Allpass-Ketten verteilen die Energie eines Impulses frequenzabhängig über die Zeit. In SPRING sitzen vier kurze Stufen pro Kanal mit unterschiedlichen Umlaufzeiten in der Rückkopplung. [Paper](https://link.springer.com/article/10.1155/2011/646134) · [Hörbeispiele](https://research.spa.aalto.fi/publications/papers/jasp-spring/)
- Dattorro, *Effect Design, Part 1*, JAES 1997. DIFFUSE nutzt Allpass-Diffusion und zwei unterschiedlich lange, leicht modulierte, gekreuzt rückgekoppelte Delay-Linien. Das ist die eigene Implementierung einer klassischen Reverb-Topologie. [Paper](https://aes.org/publications/elibrary/elibrary-page/?id=10160)
- Griesinger, *Uncolored Acoustic Enhancement Through Multiple Time Variant Processors*. Als Perspektive aus Lexicons Entwicklung erklärt der Beitrag, wie Zeitvariation stationäre Färbungen in rezirkulierenden Systemen reduzieren kann. DIFFUSE setzt dafür kleine gegenläufige Delay-Modulation ein. [Paper](https://www.ioa.org.uk/system/files/publications/D%20GRIESINGER%20UNCOLORED%20ACOUSTIC%20ENHANCEMENT%20THROUGH%20MULTIPLE%20TIME%20VARIANT%20PROCESSORS.pdf)

## Echo feedback band

Drag the left edge for the low cut and the right edge for the high cut. Drag inside the band to move both edges together on a logarithmic frequency scale. The displayed curve includes the clock-dependent bandwidth limit. Both stereo taps use the selected filters, and the filtered main tap feeds back into the delay. The dry output stays outside the band filter. Both cutoffs are stored with the patch and can be automated.

PURE uses smoothed post-circuit gain to reduce the level gap at low and medium Drive. Its existing mixer drive still increases level as Drive rises, and the extra correction tapers toward the top of the control range.


## Play modulation and record the echo band

Choose **SHAPE** and **DESTINATION** in the modulation panel. S&H, sine, triangle, ramp and square share the modulation clock, depth and slew. RATE can still link to the arp clock. LOCK follows transport and NOTE restarts the motion on a note.

PUNCH can be momentary (**HOLD**) or latched (**TOGGLE**).

With **NOTE ECHO** on the ribbon, **NOTE FOLLOW** in FX / PLAY controls how much each echo pitch moves both cutoffs. The graph shows the active response and the handles edit the underlying band. The **Spring Steps** preset has this routing enabled.

In Live, arm Arrangement Automation and start Arrangement Record. Click **REC BAND** in the open plugin editor, switch back to SYNTH and play the ribbon in NOTE ECHO mode. The captured motion is exposed to the host as **Echo Band Motion**. Click REC BAND again to finish the gesture, then select **PLAYBACK** in the band mode menu to replay that lane. LIVE derives the movement from the note repeats, and PLAYBACK uses the automation lane. The editor sends changes from a message-thread timer, with timing subject to the host and the audio buffer size. Keep the editor open while recording. The DAW controls where automation is written.


## Automatic gesture capture

While audio is processing, dvd.bass continuously records the last four bars of controls into a beat-relative ring buffer. Choose 1, 2 or 4 bars and click **REPLAY** in the top bar. Playback starts immediately and loops the chosen window at the current tempo. **STOP** returns to the live controls. Capture resumes after stopping. The window uses four beats per bar, and the standalone clock uses the plugin's fallback tempo. If fewer beats are available, the oldest captured position fills the missing part at the beginning.

The loop includes XY, Ribbon, Punch, cutoff, resonance, drive, the four FX surfaces, both echo filter edges and the generated Echo Band Motion. It records movement over the current patch. Note Echo can retrigger from the replayed Ribbon when you feed the instrument notes in Note Echo mode. Play a note or MIDI clip to hear the gesture. Host automation values stay editable while the internal loop runs. The last selected loop is saved in the project state and is available after reopening.
