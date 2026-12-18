# About the 100,800-definition blueprint library

The uploaded Universal 100K library is 280 source identities (10 per department, 28 departments) multiplied by
character / motion / space / synthesis-method / articulation axes (360 variants per source). It is a combinatorial
grid, not 100,800 independent sounds.

Trinity implements it as a generator: the 280 sources are hand-authored recipes for this engine
(Source/UniverseSources.cpp) and the axes are parameter transformations (Source/UniverseGenerator.cpp).
The synthesis-method axis is dropped because Trinity has one engine (2 oscillators + filter + FX).
Fidelity grades A/B/C per department are shown in the UNIVERSE tab.
