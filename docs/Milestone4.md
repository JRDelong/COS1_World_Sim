<h1>Final Features</h1>
Profile system
Store System
Personality System
Life Event System
Chronicle Log
Diplomacy
Biome and Race systems
basic Agent need system

<h1>Refactoring Improvements</h1>
Refactored the large Sim.cpp into much smaller SimTypes, SimUtils, DiplomacySystem,
PersonalitySystem and AgentAI.
Seperated Store into StoreUI
Seperated mainMenu from ConsoleUI

<h1>Bug Fixes</h1>
Fixed the profile load starting a new game instead of leading into menu to decide new game or load game
Fixed lifetime Achievements and New Game Achievements allowing for achievement points to be earned every new game.
Fixed the error with save/load progress. Now it no longer causes a forced new game or loading just the profile.

<h1>Usability Updates</h1>
Chronicle Log allows for a clearer picture of the events in game. 
Tags show CIV event, Achievement event.
menus work cleanly and the overall ability to work through the system.