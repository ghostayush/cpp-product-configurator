#include <iostream>
#include <limits>
#include "Database.h"
#include "ConfiguratorEngine.h"
#include "Configuration.h"

static void printMenu() {
    std::cout << "\n===== C++ Product Configurator (CPQ-style) =====\n"
              << "1. View catalog\n"
              << "2. Select a component\n"
              << "3. View current configuration\n"
              << "4. Validate configuration\n"
              << "5. Save configuration\n"
              << "6. Load a saved configuration\n"
              << "7. List saved configurations\n"
              << "8. Reset catalog to sample data\n"
              << "0. Quit\n"
              << "Choice: ";
}

static int readInt() {
    int value;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter a number: ";
    }
    return value;
}

static void viewCatalog(const ConfiguratorEngine& engine) {
    for (const auto& category : engine.categories()) {
        std::cout << "\n[" << category << "]\n";
        for (const auto& comp : engine.componentsInCategory(category)) {
            std::cout << "  (" << comp.id() << ") " << comp.describe() << "\n";
        }
    }
}

static void selectComponent(const ConfiguratorEngine& engine, Configuration& config) {
    std::cout << "Enter component ID to select: ";
    int id = readInt();
    for (const auto& comp : engine.catalog()) {
        if (comp.id() == id) {
            config.select(comp);
            std::cout << "Selected: " << comp.describe() << "\n";
            return;
        }
    }
    std::cout << "No component with that ID.\n";
}

static void validate(const ConfiguratorEngine& engine, const Configuration& config) {
    auto result = engine.validate(config);
    if (result.valid) {
        std::cout << "Configuration is VALID.\n";
    } else {
        std::cout << "Configuration is INVALID:\n";
        for (const auto& v : result.violations) std::cout << "  - " << v << "\n";
    }
}

int main() {
    Database db("configurator.db");
    db.initSchema();
    if (db.loadComponents().empty()) {
        db.seedSampleCatalog();
        std::cout << "Initialized database with sample catalog.\n";
    }

    ConfiguratorEngine engine(db);
    Configuration config;

    while (true) {
        printMenu();
        int choice = readInt();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 1) {
            viewCatalog(engine);
        } else if (choice == 2) {
            selectComponent(engine, config);
        } else if (choice == 3) {
            std::cout << "\nCurrent configuration:\n" << config.describe() << "\n";
        } else if (choice == 4) {
            validate(engine, config);
        } else if (choice == 5) {
            std::cout << "Name this configuration: ";
            std::string name;
            std::getline(std::cin, name);
            engine.database().saveConfiguration(name, config);
            std::cout << "Saved as '" << name << "'.\n";
        } else if (choice == 6) {
            std::cout << "Enter saved configuration name: ";
            std::string name;
            std::getline(std::cin, name);
            Configuration loaded;
            if (engine.database().loadConfiguration(name, loaded)) {
                config = loaded;
                std::cout << "Loaded '" << name << "'.\n" << config.describe() << "\n";
            } else {
                std::cout << "No saved configuration named '" << name << "'.\n";
            }
        } else if (choice == 7) {
            auto names = engine.database().listSavedConfigurations();
            if (names.empty()) {
                std::cout << "No saved configurations yet.\n";
            } else {
                std::cout << "Saved configurations:\n";
                for (const auto& n : names) std::cout << "  - " << n << "\n";
            }
        } else if (choice == 8) {
            db.seedSampleCatalog();
            std::cout << "Catalog reset to sample data. Restart the program to reload it.\n";
        } else if (choice == 0) {
            std::cout << "Goodbye.\n";
            break;
        } else {
            std::cout << "Unknown option.\n";
        }
    }
    return 0;
}
