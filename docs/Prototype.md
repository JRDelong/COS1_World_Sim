           Main --MainMenu
            |
    SIM - WorldData - Store
            |
      LifeEventSystem

WorldData tracks everything related to the world. From races. to the biomes and the playerpoints used for purchasing new things.
Store keeps track of the buying and implementing of Biomes and Races to add to the world.
LifeEventSystem keeps track of life events the agents experience. Very minor and 1+1=2 style of implementation.
Keeps track of relationships between agents. Each agent is a civilization and not individule.

Users can load a game, pick the first biome and race, speed up and slow down time, buy from store. Pause game,
resume game, and check achievements.
