<br>

# Project & Portfolio 1

### Jacob DeLong

Hello my name is Jacob DeLong. I am a student from South Carolina. The purpose of this repository is to practice development using version control. This work will help me begin to build a portfolio of skills and accomplishment that can be shared in the future.

<br>

## 📢 &nbsp; Weekly Stand Up

Each week I will summarize my milestone activity and progress by writing a stand-up. A stand-up is meant to be a succinct update on how things are going. Use these prompts as a guide on what to write about:

⚙️ Overview - What I worked on this past week
<br>
🌵 Challenges - What problems did I have & how I'm addressing them
<br>
🏆 Accomplishments - What is something I "leveled up" on this week
<br>
🔮 Next Steps - What I plan to prioritize and do next

<br>

### Week 1

Over the passed week I worked on building up the classes used for the program I am making. I also implemented version control through Markdown though I am still learning how to properly utilize the program.

### Week 2

I am currently fine-tuning file architecture, organization, proper pacing for the game since it is running on a tick clock and implementation of some minor features that give a better grasp than just sitting at a screen. Current Challenges are finding a fine line between a feature and a problem. SO far it is being managed but it is close. Had to rework all files and consolidate it down into four key files in .h and .cpp.
This might be dumb but I learned a quicker way to add forgotten markers like "" or <> that does not require erasing or adding one by one. If you highlight the area and push the open end of the marker, the closed end automatically follows in the correct place.
Next step is a Profile or Save/Load system to continue playing the game and not starting over.

### Week 3

Refactoring files to make them easier to manage. created new classes for AgentAI, Dimplomacy, Combatsystem and StoreUI. Finetuning the play loop. so far still do not have an actual end game. Installed a Profile system to save and load from. You can view and create the Profile then decide to start a new game or load an current one. Next step is undecided. The game feels more or less complete. Maybe create an endgame to have the game end. But watching the world is enjoyable too. In milestone 3 i have finished wiring the profile and save/load system together.
I have added some improvements in the game by creating a personality rather literally into the game.
Now elves are snobs and dwarves are rude drunks. As you would expect from both races. Humans are troublesome and tend to be terrible expansionists and the like.
The planned out developments for the game has been completed and now it is a matter of being happy with what is made.
For the code itself, I have expanded from the four main classes to other subclasses(Still actual classes) to help manage some of the workload and make it easier to read and debug when needed. Sim now has SimTypes and SimUtils to help handle the different tasks of the simulation.
PersonalitySystem adds that little flare of life into the game to make it a bit humorous though I have found it repetitious. I do not know enough to change that for now.

### Week 4

OK so Week 4 has some more or less different kinds of challenges. Primarily. I need to figure out how to properly keep my documentation in order and remember to actually do them. Yes that sounds like an easy task but the thing is....I forget things. I don't mean walk into the kitchen and forget why I went in there. Though that does happen too. No. I mean I have already forgotten what I learned in this class and what I have been making. Joy. So how can I fix this? Well. Notes. Lots of notes. And rereading every line of code I already have. Joy of Joys. So what do I have so far?

🛠️ Project Progress:
After refactoring I have split my classes into many more systems. My 4 classes been sheered down to 
Simtypes, SimUtils, AgentAI, CombatSystem, ConsoleUI, DiplomacySystem, LifeEventSystem, MainMenu, ObserverSession, PersonalitySystem, Profile, ProfileManager, ProfileUI, Sim, Store, StoreUI, and WorldData. So lots more than 4. 

🌱 Reflection and Growth:
I learned that doing too much in one area could cause another area to suffer. I at first wanted everything in its own class and to me that was defined as EVERYTHING  Simulation related went into my SIM class. As you would expect, as the functions grew that became not only unrealistic but a nightmare to work with as well.

I have Learned to slowly pair down my code to the classes, and changed my mindset from everything into a single class, to instead the mindset of "It takes as much as it takes." meaning if I make new functions, they should have their own class so if anything goes wrong I can check each small file instead of one massive file.

🌍 Something to Explore.
This week I am not so much exploring as much as I am making sure my code is as clean as I need it to be to not only function, but also be more easily maintained. I will be working on documentation as well to make sure project design can be followed.
