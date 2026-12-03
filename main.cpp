#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <algorithm>
#include <array>
#include <iostream>

enum Etat
{
    MENU,
    PARAMETRES,
    LEVEL
};

int main()
{
    Etat etatActuel = MENU;

    // =========================
    // FENETRE
    // =========================

    sf::RenderWindow window(
        sf::VideoMode::getDesktopMode(),
        "Dactylo Speed Simulator",
        sf::Style::Fullscreen
    );

    // =========================
    // MENU
    // =========================

    sf::Texture menuTexture;
    if (!menuTexture.loadFromFile("bin/Debug/fond.png"))
    {
        std::cout << "Impossible de charger fond.png" << std::endl;
        return -1;
    }

    sf::Sprite menuSprite(menuTexture);
    menuSprite.setScale(
        static_cast<float>(window.getSize().x) / static_cast<float>(menuTexture.getSize().x),
        static_cast<float>(window.getSize().y) / static_cast<float>(menuTexture.getSize().y)
    );

    // =========================
    // LEVEL
    // =========================

    sf::Texture levelTexture;
    if (!levelTexture.loadFromFile("bin/Debug/fond_level.png"))
    {
        std::cout << "Impossible de charger fond_level.png" << std::endl;
        return -1;
    }

    sf::Sprite levelSprite(levelTexture);
    levelSprite.setScale(
        static_cast<float>(window.getSize().x) / static_cast<float>(levelTexture.getSize().x),
        static_cast<float>(window.getSize().y) / static_cast<float>(levelTexture.getSize().y)
    );

    // =========================
    // PARAMETRES
    // =========================

    sf::Texture paramTexture;
    if (!paramTexture.loadFromFile("bin/Debug/fond_param.png"))
    {
        std::cout << "Impossible de charger fond_param.png" << std::endl;
        return -1;
    }

    sf::Sprite paramSprite(paramTexture);
    paramSprite.setScale(
        static_cast<float>(window.getSize().x) / static_cast<float>(paramTexture.getSize().x),
        static_cast<float>(window.getSize().y) / static_cast<float>(paramTexture.getSize().y)
    );

    // =========================
    // ICONES VOLUME
    // =========================

    sf::Texture volume20Texture;
    sf::Texture volume30Texture;
    sf::Texture volume40Texture;
    sf::Texture volume50Texture;
    sf::Texture volume60Texture;
    sf::Texture volume70Texture;
    sf::Texture volume80Texture;

    const std::array<std::pair<sf::Texture*, const char*>, 7> iconesVolume = {{
        {&volume20Texture, "bin/Debug/volume/volume_20.png"},
        {&volume30Texture, "bin/Debug/volume/volume_30.png"},
        {&volume40Texture, "bin/Debug/volume/volume_40.png"},
        {&volume50Texture, "bin/Debug/volume/volume_50.png"},
        {&volume60Texture, "bin/Debug/volume/volume_60.png"},
        {&volume70Texture, "bin/Debug/volume/volume_70.png"},
        {&volume80Texture, "bin/Debug/volume/volume_80.png"}
    }};

    for (const auto& [tex, path] : iconesVolume)
    {
        if (!tex->loadFromFile(path))
        {
            std::cout << "Impossible de charger " << path << std::endl;
            return -1;
        }
    }

    sf::Sprite volumeSprite(volume50Texture);

    // =========================
    // POLICE
    // =========================

    sf::Font font;
    if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cout << "Impossible de charger la police" << std::endl;
        return -1;
    }

    // =========================
    // VALEURS PARAMETRES
    // =========================

    int volume = 50;

    int tailleTexte = 1;
    // 0 = PETITE
    // 1 = MOYENNE
    // 2 = GRANDE

    sf::Text texteTaille;
    texteTaille.setFont(font);
    texteTaille.setCharacterSize(55);
    texteTaille.setFillColor(sf::Color::Black);

    // =========================
    // BOUTONS MENU
    // =========================

    sf::FloatRect boutonJouer(783.f, 250.f, 330.f, 95.f);
    sf::FloatRect boutonParametres(783.f, 370.f, 330.f, 95.f);
    sf::FloatRect boutonQuitter(783.f, 490.f, 330.f, 95.f);

    // =========================
    // BOUTON RETOUR LEVEL
    // =========================

    sf::FloatRect boutonRetour(228.f, 108.f, 240.f, 90.f);

    // =========================
    // BOUTONS PARAMETRES
    // =========================

    sf::FloatRect boutonMenuParam(228.f, 102.f, 240.f, 90.f);
    sf::FloatRect boutonAppliquer(1458.f, 102.f, 240.f, 90.f);

    sf::FloatRect volumeMoins(470.f, 385.f, 170.f, 110.f);
    sf::FloatRect volumePlus(1310.f, 385.f, 170.f, 110.f);
    sf::FloatRect zoneVolume(660.f, 385.f, 620.f, 110.f);

    volumeSprite.setPosition(zoneVolume.left, zoneVolume.top);

    sf::FloatRect texteMoins(470.f, 625.f, 170.f, 110.f);
    sf::FloatRect textePlus(1310.f, 625.f, 170.f, 110.f);
    sf::FloatRect zoneTexte(660.f, 625.f, 620.f, 110.f);

    // =========================
    // BOUCLE PRINCIPALE
    // =========================

    while (window.isOpen())
    {
        sf::Event event;

        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }

            if (event.type == sf::Event::KeyPressed)
            {
                if (event.key.code == sf::Keyboard::Escape)
                {
                    if (etatActuel == MENU)
                    {
                        window.close();
                    }
                    else
                    {
                        etatActuel = MENU;
                    }
                }
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left)
            {
                sf::Vector2f souris = window.mapPixelToCoords(sf::Mouse::getPosition(window));

                if (etatActuel == MENU)
                {
                    if (boutonJouer.contains(souris))
                    {
                        etatActuel = LEVEL;
                    }
                    else if (boutonParametres.contains(souris))
                    {
                        etatActuel = PARAMETRES;
                    }
                    else if (boutonQuitter.contains(souris))
                    {
                        window.close();
                    }
                }
                else if (etatActuel == LEVEL)
                {
                    if (boutonRetour.contains(souris))
                    {
                        etatActuel = MENU;
                    }
                }
                else if (etatActuel == PARAMETRES)
                {
                    if (boutonMenuParam.contains(souris))
                    {
                        etatActuel = MENU;
                    }
                    else if (boutonAppliquer.contains(souris))
                    {
                        std::cout << "PARAMETRES APPLIQUES (Volume: " << volume
                                  << ", Taille: " << tailleTexte << ")" << std::endl;
                    }
                    else if (volumeMoins.contains(souris))
                    {
                        volume = std::max(20, volume - 10);
                    }
                    else if (volumePlus.contains(souris))
                    {
                        volume = std::min(80, volume + 10);
                    }
                    else if (texteMoins.contains(souris))
                    {
                        tailleTexte = std::max(0, tailleTexte - 1);
                    }
                    else if (textePlus.contains(souris))
                    {
                        tailleTexte = std::min(2, tailleTexte + 1);
                    }
                }
            }
        }

        // Mise a jour du texte de taille
        if (tailleTexte == 0)
        {
            texteTaille.setString("PETITE");
        }
        else if (tailleTexte == 1)
        {
            texteTaille.setString("MOYENNE");
        }
        else
        {
            texteTaille.setString("GRANDE");
        }

        sf::FloatRect bounds = texteTaille.getLocalBounds();
        texteTaille.setOrigin(
            bounds.left + bounds.width / 2.f,
            bounds.top + bounds.height / 2.f
        );
        texteTaille.setPosition(
            zoneTexte.left + zoneTexte.width / 2.f,
            zoneTexte.top + zoneTexte.height / 2.f
        );

        // Mise a jour de l'icone de volume
        if (volume <= 20)
        {
            volumeSprite.setTexture(volume20Texture, true);
        }
        else if (volume == 30)
        {
            volumeSprite.setTexture(volume30Texture, true);
        }
        else if (volume == 40)
        {
            volumeSprite.setTexture(volume40Texture, true);
        }
        else if (volume == 50)
        {
            volumeSprite.setTexture(volume50Texture, true);
        }
        else if (volume == 60)
        {
            volumeSprite.setTexture(volume60Texture, true);
        }
        else if (volume == 70)
        {
            volumeSprite.setTexture(volume70Texture, true);
        }
        else
        {
            volumeSprite.setTexture(volume80Texture, true);
        }

        const sf::Texture* texActuelle = volumeSprite.getTexture();
        if (texActuelle != nullptr && texActuelle->getSize().x > 0 && texActuelle->getSize().y > 0)
        {
            float texW = static_cast<float>(texActuelle->getSize().x);
            float texH = static_cast<float>(texActuelle->getSize().y);

            float scaleX = zoneVolume.width / texW;
            float scaleY = zoneVolume.height / texH;
            float scale = std::min(scaleX, scaleY) * 0.75f;

            volumeSprite.setScale(scale, scale);

            float largeurImage = texW * scale;
            float hauteurImage = texH * scale;

            volumeSprite.setPosition(
                zoneVolume.left + (zoneVolume.width - largeurImage) / 2.f,
                zoneVolume.top + (zoneVolume.height - hauteurImage) / 2.f
            );
        }

        // Rendu
        window.clear();

        if (etatActuel == MENU)
        {
            window.draw(menuSprite);
        }
        else if (etatActuel == LEVEL)
        {
            window.draw(levelSprite);
        }
        else if (etatActuel == PARAMETRES)
        {
            window.draw(paramSprite);
            window.draw(volumeSprite);
            window.draw(texteTaille);
        }

        window.display();
    }

    return 0;
}
