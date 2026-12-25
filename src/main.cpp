#include "Framework/GameManager.hpp"
#include "GameWorld/GameWorld.hpp"

#include <memory>

int main(int argc, char **argv) {
    return GameManager::Instance().Play(argc, argv, std::make_shared<GameWorld>());
}
