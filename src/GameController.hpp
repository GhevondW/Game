
#ifndef GameController_hpp
#define GameController_hpp

#include <SFML/Graphics.hpp>
#include <memory>
#include "Models/Element.h"
#include "DataProviders/ConfigDataProvider.h"
#include "Board.h"
#include "UI/Menu.h"
#include "UI/GameOverScreen.h"

enum GameStatus {
    Failed,
    Ok
};

class GameController {

public :
    GameController();

    void StartGame();
    void UpdateGameStatus(GameStatus status);

private:

    enum class AppState { MainMenu, Playing, GameOver };

    bool _LoadInitialData();
    void _StartNewGame();
    void _Run();
    void _HandleEvent(const sf::Event& event);
    void _Update(float dt);
    void _Draw();

private:
    GameStatus                                      _gameStatus = Ok;
    AppState                                        _appState = AppState::MainMenu;
    std::unique_ptr<sf::RenderWindow>               _app{nullptr};

    std::shared_ptr<game::IConfigDataProvider>      _config_dp{ nullptr };
    std::shared_ptr<game::IResourceDataProvider>    _resource_dp{ nullptr };
    std::shared_ptr<game::IElementFactory>		    _factory{ nullptr };
    std::shared_ptr<game::IScoreManager>            _score_manager{ nullptr };
    std::unique_ptr<game::IBoard>                   _board{ nullptr };
    std::shared_ptr<game::KernelProvider>           _kernels{ nullptr };

    std::unique_ptr<game::ui::Menu>                 _menu{ nullptr };
    std::unique_ptr<game::ui::GameOverScreen>       _game_over{ nullptr };
};

#endif /* GameController_hpp */
