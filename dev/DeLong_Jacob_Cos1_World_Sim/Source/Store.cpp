#include "Store.h"

#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <cstdio>
#include <limits>

Store::Store(const std::string& file)
    : saveFile(file)
{
    Load();
}

// ------------------------------------------------------------
// IDENTIFIERS
// ------------------------------------------------------------

std::string Store::GetRaceID(const RacePreset& race) const
{
    return race.speciesName;
}

int Store::GetBiomeID(BiomeType biome) const
{
    return static_cast<int>(biome);
}

// ------------------------------------------------------------
// PERSISTENCE
// ------------------------------------------------------------

bool Store::Load()
{
    unlockedRaces.clear();
    unlockedBiomes.clear();

    // Automatically unlock anything with no purchase cost.
    const std::vector<RacePreset> races = Race::GetStarterCatalog();

    for (const RacePreset& race : races)
    {
        if (race.costOP <= 0)
        {
            unlockedRaces.insert(GetRaceID(race));
        }
    }

    const std::vector<BiomePreset> biomes = Biome::GetStarterCatalog();

    for (const BiomePreset& biome : biomes)
    {
        if (biome.costOP <= 0)
        {
            unlockedBiomes.insert(GetBiomeID(biome.type));
        }
    }

    std::ifstream file(saveFile);

    // A missing save file is normal for a new player.
    if (!file.is_open())
    {
        return true;
    }

    std::string header;
    int version = 0;

    file >> header >> version;

    if (header != "WORLD_NEXUS_STORE" || version != 1)
    {
        return false;
    }

    std::string type;
    std::string raceID;
    int biomeID = 0;

    while (file >> type)
    {
        if (type == "RACE")
        {
            file >> std::quoted(raceID);

            if (file)
            {
                unlockedRaces.insert(raceID);
            }
        }
        else if (type == "BIOME")
        {
            file >> biomeID;

            if (file)
            {
                unlockedBiomes.insert(biomeID);
            }
        }
        else
        {
            // Ignore unknown record types.
            std::string ignored;
            std::getline(file, ignored);
        }

        if (!file)
        {
            break;
        }
    }

    return !file.bad();
}

bool Store::Save() const
{
    const std::string temporaryFile = saveFile + ".tmp";

    {
        std::ofstream file(temporaryFile, std::ios::trunc);

        if (!file.is_open())
        {
            return false;
        }

        file << "WORLD_NEXUS_STORE 1\n";

        for (const std::string& raceID : unlockedRaces)
        {
            file << "RACE " << std::quoted(raceID) << "\n";
        }

        for (int biomeID : unlockedBiomes)
        {
            file << "BIOME " << biomeID << "\n";
        }

        file.flush();

        if (!file.good())
        {
            file.close();
            std::remove(temporaryFile.c_str());
            return false;
        }
    }

    // Replace the old save file with the completed temporary file.
    std::remove(saveFile.c_str());

    if (std::rename(temporaryFile.c_str(), saveFile.c_str()) != 0)
    {
        std::remove(temporaryFile.c_str());
        return false;
    }

    return true;
}

// ------------------------------------------------------------
// UNLOCK CHECKS
// ------------------------------------------------------------

bool Store::IsRaceUnlocked(const RacePreset& race) const
{
    return unlockedRaces.find(GetRaceID(race)) != unlockedRaces.end();
}

bool Store::IsBiomeUnlocked(BiomeType biome) const
{
    return unlockedBiomes.find(GetBiomeID(biome)) != unlockedBiomes.end();
}

// ------------------------------------------------------------
// RACE PURCHASE
// ------------------------------------------------------------

bool Store::PurchaseRace(std::size_t index, Player& overseer)
{
    const std::vector<RacePreset> races = Race::GetStarterCatalog();

    if (index >= races.size())
    {
        return false;
    }

    const RacePreset& race = races[index];
    const std::string raceID = GetRaceID(race);

    if (IsRaceUnlocked(race))
    {
        std::cout << "\nYou already own this race.\n";
        return false;
    }

    if (race.costOP < 0)
    {
        std::cout << "\nThis race has an invalid price.\n";
        return false;
    }

    if (overseer.GetOverseerPoints() < race.costOP)
    {
        std::cout << "\nYou do not have enough Overseer Points.\n";
        return false;
    }

    if (!overseer.SpendPoints(race.costOP))
    {
        return false;
    }

    unlockedRaces.insert(raceID);

    if (!Save())
    {
        unlockedRaces.erase(raceID);
        overseer.EarnPoints(race.costOP);

        std::cout << "\nPurchase failed. Your points have been refunded.\n";
        return false;
    }

    std::cout << "\nPurchase successful!\n";
    std::cout << race.speciesName << " has been unlocked.\n";

    return true;
}

// ------------------------------------------------------------
// BIOME PURCHASE
// ------------------------------------------------------------

bool Store::PurchaseBiome(std::size_t index, Player& overseer)
{
    const std::vector<BiomePreset> biomes = Biome::GetStarterCatalog();

    if (index >= biomes.size())
    {
        return false;
    }

    const BiomePreset& biome = biomes[index];
    const int biomeID = GetBiomeID(biome.type);

    if (IsBiomeUnlocked(biome.type))
    {
        std::cout << "\nYou already own this biome.\n";
        return false;
    }

    if (biome.costOP < 0)
    {
        std::cout << "\nThis biome has an invalid price.\n";
        return false;
    }

    if (overseer.GetOverseerPoints() < biome.costOP)
    {
        std::cout << "\nYou do not have enough Overseer Points.\n";
        return false;
    }

    if (!overseer.SpendPoints(biome.costOP))
    {
        return false;
    }

    unlockedBiomes.insert(biomeID);

    if (!Save())
    {
        unlockedBiomes.erase(biomeID);
        overseer.EarnPoints(biome.costOP);

        std::cout << "\nPurchase failed. Your points have been refunded.\n";
        return false;
    }

    std::cout << "\nPurchase successful!\n";
    std::cout << biome.name << " has been unlocked.\n";

    return true;
}

// ------------------------------------------------------------
// STORE MAIN MENU
// ------------------------------------------------------------

void Store::Show(Player& overseer)
{
    ShowMainMenu(overseer);
}

void Store::ShowMainMenu(Player& overseer)
{
    bool running = true;

    while (running)
    {
        ClearConsole();

        std::cout << "========================================\n";
        std::cout << "             WORLD NEXUS STORE          \n";
        std::cout << "========================================\n\n";

        std::cout << "Overseer Points: "
            << overseer.GetOverseerPoints() << " OP\n\n";

        std::cout << "1. Race Collection\n";
        std::cout << "2. Biome Collection\n";
        std::cout << "0. Return\n\n";

        std::cout << "Select an option: ";

        std::string input;
        std::getline(std::cin, input);

        if (input == "1")
        {
            ShowRaceStore(overseer);
        }
        else if (input == "2")
        {
            ShowBiomeStore(overseer);
        }
        else if (input == "0")
        {
            running = false;
        }
        else
        {
            std::cout << "\nInvalid selection.\n";
            Pause();
        }
    }
}

// ------------------------------------------------------------
// RACE STORE
// ------------------------------------------------------------

void Store::ShowRaceStore(Player& overseer)
{
    bool running = true;

    while (running)
    {
        ClearConsole();

        std::cout << "========================================\n";
        std::cout << "             RACE COLLECTION            \n";
        std::cout << "========================================\n\n";

        DisplayRaceCatalog(overseer);

        std::cout << "\nOverseer Points: "
            << overseer.GetOverseerPoints() << " OP\n\n";

        std::cout << "Enter an item number to purchase.\n";
        std::cout << "0. Return to Store\n\n";

        std::cout << "Selection: ";

        std::string input;
        std::getline(std::cin, input);

        if (input == "0")
        {
            running = false;
            continue;
        }

        try
        {
            const int selection = std::stoi(input);

            if (selection < 1)
            {
                std::cout << "\nInvalid selection.\n";
                Pause();
                continue;
            }

            const bool purchased =
                PurchaseRace(static_cast<std::size_t>(selection - 1), overseer);

            if (!purchased)
            {
                Pause();
            }
            else
            {
                Pause();
            }
        }
        catch (...)
        {
            std::cout << "\nPlease enter a valid number.\n";
            Pause();
        }
    }
}

// ------------------------------------------------------------
// BIOME STORE
// ------------------------------------------------------------

void Store::ShowBiomeStore(Player& overseer)
{
    bool running = true;

    while (running)
    {
        ClearConsole();

        std::cout << "========================================\n";
        std::cout << "            BIOME COLLECTION            \n";
        std::cout << "========================================\n\n";

        DisplayBiomeCatalog(overseer);

        std::cout << "\nOverseer Points: "
            << overseer.GetOverseerPoints() << " OP\n\n";

        std::cout << "Enter an item number to purchase.\n";
        std::cout << "0. Return to Store\n\n";

        std::cout << "Selection: ";

        std::string input;
        std::getline(std::cin, input);

        if (input == "0")
        {
            running = false;
            continue;
        }

        try
        {
            const int selection = std::stoi(input);

            if (selection < 1)
            {
                std::cout << "\nInvalid selection.\n";
                Pause();
                continue;
            }

            PurchaseBiome(
                static_cast<std::size_t>(selection - 1),
                overseer
            );

            Pause();
        }
        catch (...)
        {
            std::cout << "\nPlease enter a valid number.\n";
            Pause();
        }
    }
}

// ------------------------------------------------------------
// DISPLAY RACE CATALOG
// ------------------------------------------------------------

void Store::DisplayRaceCatalog(const Player& overseer) const
{
    const std::vector<RacePreset> races = Race::GetStarterCatalog();

    for (std::size_t i = 0; i < races.size(); ++i)
    {
        const RacePreset& race = races[i];

        std::cout << "----------------------------------------\n";
        std::cout << i + 1 << ". " << race.factionName << "\n";

        std::cout << "Species: " << race.speciesName << "\n";
        std::cout << "Preferred Biome: "
            << Biome::ToString(race.preferredBiome) << "\n";

        std::cout << "Aggression: " << race.startingAggression << "\n";
        std::cout << "Adaptability: " << race.startingAdaptability << "\n";

        std::cout << "Description: " << race.summary << "\n";

        if (IsRaceUnlocked(race))
        {
            std::cout << "Status: OWNED\n";
        }
        else
        {
            std::cout << "Price: " << race.costOP << " OP\n";

            if (overseer.GetOverseerPoints() >= race.costOP)
            {
                std::cout << "Status: AVAILABLE\n";
            }
            else
            {
                std::cout << "Status: INSUFFICIENT OP\n";
            }
        }
    }

    std::cout << "----------------------------------------\n";
}

// ------------------------------------------------------------
// DISPLAY BIOME CATALOG
// ------------------------------------------------------------

void Store::DisplayBiomeCatalog(const Player& overseer) const
{
    const std::vector<BiomePreset> biomes = Biome::GetStarterCatalog();

    for (std::size_t i = 0; i < biomes.size(); ++i)
    {
        const BiomePreset& biome = biomes[i];

        std::cout << "----------------------------------------\n";
        std::cout << i + 1 << ". " << biome.name << "\n";

        std::cout << "Type: " << Biome::ToString(biome.type) << "\n";
        std::cout << "Initial Food: " << biome.initialFood << "\n";
        std::cout << "Initial Materials: "
            << biome.initialMaterials << "\n";

        std::cout << "Description: " << biome.summary << "\n";

        if (IsBiomeUnlocked(biome.type))
        {
            std::cout << "Status: OWNED\n";
        }
        else
        {
            std::cout << "Price: " << biome.costOP << " OP\n";

            if (overseer.GetOverseerPoints() >= biome.costOP)
            {
                std::cout << "Status: AVAILABLE\n";
            }
            else
            {
                std::cout << "Status: INSUFFICIENT OP\n";
            }
        }
    }

    std::cout << "----------------------------------------\n";
}

// ------------------------------------------------------------
// CONSOLE UTILITIES
// ------------------------------------------------------------

void Store::ClearConsole() const
{
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void Store::Pause() const
{
    std::cout << "\nPress Enter to continue...";
    std::string input;
    std::getline(std::cin, input);
}