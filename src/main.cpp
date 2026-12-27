#include "Game.h"
#include "TypingTest.h"
#include <iostream>

int main()
{
    // Test if Coplien is OK (optional can delete)
    try
    {
        sf::Font testFont;
        if (!testFont.loadFromFile("assets/fonts/arial.ttf"))
        {
            std::cerr << "Coplien KO: unable to load assets/fonts/arial.ttf" << std::endl;
        }
        else
        {
            TypingTest original(testFont);
            original.setText("Hello world", sf::FloatRect(0.f, 0.f, 800.f, 200.f), 32);

            sf::Event keystroke{};
            keystroke.type = sf::Event::TextEntered;
            keystroke.text.unicode = 'H';
            original.handleEvent(keystroke);

            TypingTest copyConstructor(original);
            keystroke.text.unicode = 'Z';
            copyConstructor.handleEvent(keystroke);
            copyConstructor.stop();

            TypingTest copyAssignment(testFont);
            copyAssignment = original;
            copyAssignment = copyAssignment; // self-assignment

            const bool addressesOk = (&original != &copyConstructor) && (&original != &copyAssignment);
            const bool stateOk = (!original.isStopped()) && copyConstructor.isStopped()
                && (copyConstructor.getErrors() > original.getErrors());

            if (addressesOk && stateOk)
            {
                std::cout << "Coplien OK | original=" << &original
                          << " | copyConstructor=" << &copyConstructor
                          << " | copyAssignment=" << &copyAssignment << std::endl;
            }
            else
            {
                std::cerr << "Coplien KO: Coplien form is not working properly." << std::endl;
            }
        }
    }
    catch (...)
    {
        std::cerr << "Coplien KO: exception thrown during the test." << std::endl;
    }

    // END : Test if Coplien is OK (optional can delete)

    Game game;
    if (!game.init())
    {
        return -1;
    }

    game.run();
    return 0;
}
