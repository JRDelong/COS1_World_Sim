> Use this worksheet to plan the next phase of your project **before you begin coding**
> Be clear, specific, and intentional—this will guide your development this week.

---
## 📌 Project Overview

**Project Name:**
→   World Nexus
  
**What does your program currently do? (1–3 sentences)**   
→Currently allows players to choose a biome, race and store. Created a speed function to allow speeding up of time by x1, x2, and x5.

---
## 🔍 Current Progress Check  
  
**What is working right now?**   
→   Most of the functions are currently working correctly. 
  
**What is NOT working or incomplete?**   
→   The game loop still feels like a list of things occurring and not like the world has personality.
  
**What feels confusing or messy in your code?**   
→ I have done my best to maintain a code that is easy to read or at least not something that makes your eyes cross when looking at it. The Sim file is large but I do not belive confusing.

---
## 🚀 Feature Planning  
  
List the features you plan to add or improve this week.  
  
### Feature 1  
**Name:**   
→   Sim
  
**What does this feature do?**   
→   This feature controls the simulation of the program. Keeping everything running while giving a feel of what the world is reacting to.
  
**Why is this feature important?**   
→   It is the soul of the program. It decides the time of the world and how the world reacts to it.
  
---
### Feature 2  
**Name:**   
→   WorldData
  
**What does this feature do?**   
→   This holds the biome and race data of the world. It describes what is in the world and why they act the way they do.
  
**Why is this feature important?**   
→   It is important as the heart of the program that lets the program tell you what you are looking at and why they act the way they do. That dwarves likes mountains and elves want forests.
  
---
  
### Feature 3 (optional)  
**Name:**   
→   LifeEventSystem
  
**What does this feature do?**   
→   This changes a log of events to become more of a story or chronicle. The world reacts to each biome and civilization, if the people have a hero and how the hero is effecting the world.
  
**Why is this feature important?**   
→   This gives more life to the world so it isn't just a generic log of "This happened. That happened. One food found."
  
---
## 🧩 System Design Updates  
  
**Will you need to create any new classes? If so, which ones?**   
→   I am going to create a Profile class to use as a save/load feature. From there they can make a new game or continue current game.
  
**Will you modify any existing classes? How?**   
→   I plan to modify the Store class and the LifeEventSystem class to help flesh out more life. I want it to feel more like you are watching the world grow and not just a list of information.
  
**What data structures will you use (vectors, 2D vectors, etc.)?**   
→   I am currently using vectors in my data structures.

---
## 🔄 Program Flow  
  
**Describe how a user interacts with your program:**  
  
1. Program starts →   Player chooses an option on the main menu
2. User chooses →   input mode of play
3. Program responds →   Takes to if new or loading game.
4. Loop/next step →   What biome to start with, then what race.
  
---
## 🎯 Usability Improvements  
  
How will you make your program easier to use this week?  
  
- Clearer prompts:   
→   Everything is rather straight forward and clear.
  
- Better error handling:   
→   Have not made errors just yet.
  
- Improved menu/navigation:   
→   Menus are clear and direct.
  
---
## ⚠️ Potential Challenges  
  
**What do you think will be the hardest part this week?**   
→   Making the program feel more natural.
  
**What is your plan if you get stuck?**   
→   If i get stuck plan to replay it over and over till I figure out what it is that is bothering me.
  
---
  
## 📈 Level Up Goal  
  
**What skill are you focusing on improving this week?**   
→   This week I am planning to focus on improving planning and proper explanation. 
  
**What will you do to improve it?**   
(e.g., tutorial, practice, debugging, office hours)   
→   To improve it I plan on typing a few iterations of how I plan to do things for the program and asking for opinions of someone else to see if it is easy to understand and well formed.
  
---
## 🗓️ Task Breakdown (GitHub Issues Planning)  
  
List the tasks you plan to create as GitHub Issues:  
  
- [ ]   Create Profile system
- [ ]   Hook Profiles into main to run save/load
- [ ]   Give personality to the program
- [ ]   
  
---
  
## 🔥 Final Check  
  
Before you start coding, ask yourself:  
  
- [x] Do I know what I’m building this week?   
- [x] Do I know where to start?   
- [x] Did I break my work into small tasks?   
  
If yes → start coding 🚀   
If no → refine your plan first   
  
---
## 😈 Final Thought  
  
> Plan it now… or debug it later.

I have found that while planning things works well enough, I have made more progress with debugging to help work through what I want the program to do and why it might not be working that way.
