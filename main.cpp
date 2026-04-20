#include <iostream>
#include <string>
#include <list>
#include <map>
#include <functional>
#include <vector>
#include <stdexcept>

using namespace std;

class Entity {
    std::string nombre;
    int x, y;
    float health;
    int level;

public:
    Entity(std::string _nombre) : nombre(_nombre), x(0), y(0), health(100.0f), level(1) {}

    void move(int dx, int dy) { x += dx; y += dy; }

    void modifyHealth(float amount) {
        health += amount;
        if (health < 0) health = 0;
        if (health > 100) health = 100;
    }

    void levelUp() { level++; }

    void reset() {
        x = 0;
        y = 0;
        health = 100.0f;
        level = 1;
    }

    std::string getStatus() const {
        return "Entity[" + nombre + "] Lvl:" + std::to_string(level) +
               " Pos:(" + std::to_string(x) + "," + std::to_string(y) +
               ") HP:" + std::to_string(health);
    }
};

using Command = std::function<void(const std::list<std::string>&)>;

class CommandCenter {
private:
    std::map<std::string, Command> commands;
    std::list<std::string> history;
    Entity& entity;

    using MacroSteps = std::list<std::pair<std::string, std::list<std::string>>>;
    std::map<std::string, MacroSteps> macros;

public:
    CommandCenter(Entity& e) : entity(e) {}

    void registerCommand(const std::string& name, Command cmd) {
        commands[name] = cmd;
    }

    void removeCommand(const std::string& name) {
        auto it = commands.find(name);
        if (it != commands.end()) {
            commands.erase(it);
            std::cout << "Comando '" << name << "' eliminado.\n";
        }
    }


    bool execute(const std::string& name, const std::list<std::string>& args) {
        std::map<std::string, Command>::iterator it = commands.find(name);

        if (it == commands.end()) {
            std::cout << "Error: Comando '" << name << "' no encontrado.\n";
            return false;
        }

        std::string before = entity.getStatus();

        try {
            it->second(args);
        } catch (const std::exception& e) {
            std::cout << "Error en '" << name << "': " << e.what() << "\n";
            return false;
        }

        std::string after = entity.getStatus();
        std::string entry = "Cmd: " + name + " | Antes: " + before + " | Despues: " + after;
        history.push_back(entry);

        return true;
    }

    void registerMacro(const std::string& name, const MacroSteps& steps) {
        macros[name] = steps;
    }

    void executeMacro(const std::string& name) {
        auto itMacro = macros.find(name);
        if (itMacro == macros.end()) {
            std::cout << "Error: Macro '" << name << "' no encontrada.\n";
            return;
        }

        std::cout << "--- Iniciando Macro: " << name << " ---\n";

        MacroSteps::iterator itStep;
        for (itStep = itMacro->second.begin(); itStep != itMacro->second.end(); ++itStep) {

            // detener si falla
            bool ok = execute(itStep->first, itStep->second);
            if (!ok) {
                std::cout << "Macro detenida por error.\n";
                break;
            }
        }

        std::cout << "--- Finalizando Macro: " << name << " ---\n";
    }

    void showHistory() {
        std::cout << "\n=== HISTORIAL ===\n";
        std::list<std::string>::iterator it;
        for (it = history.begin(); it != history.end(); ++it) {
            std::cout << *it << std::endl<<endl;
        }
    }
};


void statusCommand(Entity& e, const std::list<std::string>& args) {
    std::cout << ">>> ESTADO ACTUAL: " << e.getStatus() << std::endl;
}


class MoveFunctor {
    Entity& entity;
    int usageCount;

public:
    MoveFunctor(Entity& e) : entity(e), usageCount(0) {}

    void operator()(const std::list<std::string>& args) {
        if (args.size() != 2) throw std::runtime_error("Uso: move <x> <y>");

        auto it = args.begin();

        int dx = std::stoi(*it);
        int dy = std::stoi(*(++it));

        usageCount++;

        entity.move(dx, dy);

        std::cout << "[Move usado " << usageCount << " veces]\n";
    }
};


//agregando dos funciones libres mas
void printLevel(Entity& e, const std::list<std::string>& args) {
    std::cout << "[LEVEL] " << e.getStatus() << std::endl;
}

void fullReset(Entity& e, const std::list<std::string>& args) {
    e.reset();
    std::cout << "[FULL RESET]\n";
}

// Agregando un segundo functor que limita las veces que un personaje se peude curar 2 veces
class HealWithLimit {
    Entity& entity;
    int uses;

public:
    HealWithLimit(Entity& e) : entity(e), uses(0) {}

    void operator()(const std::list<std::string>& args) {
        if (uses >= 2)
            throw std::runtime_error("Limite alcanzado");

        float n = std::stof(args.front());
        entity.modifyHealth(n);
        uses++;
    }
};

// agregando tercer functor 3 que cuenta el daño aplicado a un personaje
class DamageTracker {
    Entity& entity;
    float totalDamage;

public:
    DamageTracker(Entity& e) : entity(e), totalDamage(0) {}

    void operator()(const std::list<std::string>& args) {
        if (args.size() != 1)
            throw std::runtime_error("Uso: dmgtrack <n>");

        float dmg = std::stof(args.front());

        entity.modifyHealth(-dmg);
        totalDamage += dmg;

        std::cout << "Dano total aplicado: " << totalDamage << std::endl;
    }
};


int main() {
    Entity player("Hombre cucaracha");
    CommandCenter center(player);


    center.registerCommand("status", [&player](const std::list<std::string>& args) {
        statusCommand(player, args);
    });

    center.registerCommand("move", MoveFunctor(player));

    center.registerCommand("heal", [&player](const std::list<std::string>& args) {
        if (args.size() != 1) throw std::runtime_error("Uso: heal <n>");
        float n = std::stof(args.front());
        player.modifyHealth(n);
    });

    center.registerCommand("damage", [&player](const std::list<std::string>& args) {
        if (args.size() != 1) throw std::runtime_error("Uso: damage <n>");
        float n = std::stof(args.front());
        player.modifyHealth(-n);
    });

    center.registerCommand("reset", [&player](const std::list<std::string>& args) {
        if (!args.empty()) throw std::runtime_error("reset no recibe argumentos");
        player.reset();
        std::cout << "[Reset aplicado]\n";
    });

    center.registerCommand("levelup", [&player](const std::list<std::string>& args) {
        player.levelUp();
    });

    std::cout << "--- PRUEBAS VALIDAS ---\n";
    center.execute("status", {});
    center.execute("move", {"10", "-5"});
    center.execute("heal", {"25.5"});
    center.execute("damage", {"10"});
    center.execute("status", {});
    center.execute("reset", {});
    center.execute("status", {});

    //  pruebas inválidas
    std::cout << "\n--- PRUEBAS INVALIDAS ---\n";
    center.execute("move", {"10"});        // falta argumento
    center.execute("heal", {"abc"});       // error conversion
    center.execute("inexistente", {});     // no existe
    center.execute("reset", {"1"});        // no debe recibir args

    std::cout << "\n--- MACROS ---\n";

    center.registerMacro("full_heal", {
        {"heal", {"100"}},
        {"status", {}}
    });

    center.registerMacro("god_mode", {
        {"levelup", {}},
        {"levelup", {}},
        {"heal", {"100"}},
        {"status", {}}
    });

    center.registerMacro("square_move", {
        {"move", {"10", "0"}},
        {"move", {"0", "10"}},
        {"status", {}}
    });

    center.executeMacro("full_heal");
    center.executeMacro("god_mode");

    center.showHistory();

    //uso de las funciones libres adicionales
    center.registerCommand("status2", [&player](const std::list<std::string>& args) {
    printLevel(player, args);
    });

    center.registerCommand("reset2", [&player](const std::list<std::string>& args) {
        fullReset(player, args);
    });

    // pueba de los functores
    center.registerCommand("dmgtrack", DamageTracker(player));
    center.registerCommand("limitedheal", HealWithLimit(player));

    std::cout << "\n--- FUNCTORS TEST ---\n";

    // DamageTracker
    center.execute("dmgtrack", {"10"});
    center.execute("dmgtrack", {"5"});
    center.execute("dmgtrack", {"20"});

    // HealWithLimit
    center.execute("limitedheal", {"15"});
    center.execute("limitedheal", {"15"});
    center.execute("limitedheal", {"15"}); // este debe fallar (límite)

    // uso de removeCommand
    std::cout << "\n--- REMOVE COMMAND TEST ---\n";

    center.execute("heal", {"20"});

    center.removeCommand("heal");

    return 0;
}