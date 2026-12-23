#include "application.hpp"
#include "game_controller.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QVariant>

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    QGuiApplication qtApplication(argc, argv);

    try {
        // The order matters: each object uses the previous one,
        // and they are destroyed in reverse order.
        Application application(
            CATALOG_DIRECTORY,
            Persistence::defaultDirectory()
        );

        GameController controller(application);

        // Temporary until there is a menu: continue the saved game,
        // or start an easy one.
        controller.resume();

        if (!controller.playing() &&
            !controller.newGame(static_cast<int>(Difficulty::Easy))) {
            return 1;
        }

        QQmlApplicationEngine engine;

        engine.setInitialProperties({
            {"controller", QVariant::fromValue(&controller)}
        });

        engine.loadFromModule("SudokuVision", "Main");

        if (engine.rootObjects().isEmpty()) {
            return 1;
        }

        const int result = qtApplication.exec();

        // Stops the timer and saves the final time.
        application.close();

        return result;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
