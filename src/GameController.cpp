#include <SFML/Graphics.hpp>
#include "GameController.hpp"
#include "Models/Element.h"
#include "Message.h"

using namespace sf;
using namespace game;

GameController::GameController() {
    _config_dp      = std::make_shared<JSONConfigDataProvider>();
    _resource_dp    = std::make_shared<JSONResourceDataProvider>();
    _kernels        = std::make_shared<KernelProvider>();
    if(_LoadInitialData()) {
        _factory    = std::make_shared<ElementFactory>(_resource_dp);
    }
}

void GameController::UpdateGameStatus(GameStatus status) {
    _gameStatus = status;
}

void GameController::StartGame() {
    UpdateGameStatus(GameStatus::Ok);

    _app = std::make_unique<RenderWindow>(VideoMode(750, 950), "Match 3", Style::Close);
    _app->setFramerateLimit(60);

    if (_config_dp && _resource_dp && _kernels && _factory)
    {
        auto size = _app->getSize();
        _menu      = std::make_unique<ui::Menu>(size.x, size.y);
        _game_over = std::make_unique<ui::GameOverScreen>(size.x, size.y);
        _appState  = AppState::MainMenu;
    }
    else {
        UpdateGameStatus(GameStatus::Failed);
    }

    _Run();
}

void GameController::_StartNewGame()
{
    auto size = _app->getSize();
    _score_manager = std::make_shared<ScoreManager>(_config_dp.get(), _factory.get());
    _board = std::make_unique<Board>(_config_dp,
        _factory,
        _score_manager,
        _kernels,
        size.x,
        size.y);

    if (!_board->Init()) {
        UpdateGameStatus(GameStatus::Failed);
        return;
    }
    _appState = AppState::Playing;
}

void GameController::_Run() {

    sf::Clock clock;
    while (_app->isOpen()) {
        const float dt = clock.restart().asSeconds();

        sf::Event event;
        while (_app->pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                _app->close();
                continue;
            }
            _HandleEvent(event);
        }

        _Update(dt);

        _app->clear(Color(204, 255, 204, 255));
        _Draw();
        _app->display();
    }
}

void GameController::_HandleEvent(const sf::Event& event)
{
    if (_gameStatus != GameStatus::Ok) return;

    switch (_appState)
    {
    case AppState::MainMenu:
    {
        auto action = _menu->HandleEvent(event, *_app);
        if (action == ui::Menu::Action::Play) _StartNewGame();
        else if (action == ui::Menu::Action::Quit) _app->close();
        break;
    }
    case AppState::Playing:
        if (_board) _board->HandleClick(event);
        break;
    case AppState::GameOver:
    {
        auto action = _game_over->HandleEvent(event, *_app);
        if (action == ui::GameOverScreen::Action::PlayAgain) _StartNewGame();
        else if (action == ui::GameOverScreen::Action::MainMenu) _appState = AppState::MainMenu;
        break;
    }
    }
}

void GameController::_Update(float dt)
{
    if (_gameStatus != GameStatus::Ok) return;

    switch (_appState)
    {
    case AppState::MainMenu:
        _menu->Update(*_app);
        break;
    case AppState::Playing:
        if (_board) _board->Update(dt);
        if (_board && _board->IsIdle() && _score_manager) {
            auto status = _score_manager->CheckGameStatus();
            if (status == IScoreController::STATUS::Won) {
                _game_over->SetResult(true);
                _appState = AppState::GameOver;
            }
            else if (status == IScoreController::STATUS::Lose) {
                _game_over->SetResult(false);
                _appState = AppState::GameOver;
            }
        }
        break;
    case AppState::GameOver:
        _game_over->Update(*_app);
        break;
    }
}

void GameController::_Draw()
{
    if (_gameStatus != GameStatus::Ok) {
        AlertMessage msg{ "Initial Data Loading Failed" };
        msg.Draw(*_app);
        return;
    }

    switch (_appState)
    {
    case AppState::MainMenu:
        _menu->Draw(*_app);
        break;
    case AppState::Playing:
        if (_board) _board->Draw(*_app);
        if (_score_manager) _score_manager->Draw(*_app);
        break;
    case AppState::GameOver:
        if (_board) _board->Draw(*_app);
        if (_score_manager) _score_manager->Draw(*_app);
        _game_over->Draw(*_app);
        break;
    }
}

bool GameController::_LoadInitialData()
{
    std::string rpath = R_PATH;
    if (_config_dp->Load(rpath + "config.json") != LoadStatus::OK) return false;
    if (_resource_dp->Load(rpath + "res.json") != LoadStatus::OK) return false;


    _kernels->AddKernel({{1,1},
                        {1,1}}, Element::TYPE::BOMB);

    _kernels->AddKernel({{1,1,1}});

    _kernels->AddKernel({{1},
                         {1},
                         {1}});

    _kernels->AddKernel({{1,1,1,1}}, Element::TYPE::VBOMB);

    _kernels->AddKernel({{1},
                         {1},
                         {1},
                         {1}}, Element::TYPE::HBOMB);

    return true;
}
