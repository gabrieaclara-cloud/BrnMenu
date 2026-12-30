#pragma once
#include <cstdint>

// ============================================================
//  OFFSETS — preencha com a versao atual do ROB RUN.
//  Sem estes valores o cheat abre mas nao acha nada.
//  Use Cheat Engine / ReClass na versao atual.
// ============================================================
namespace offsets {

    // nome do processo/modulo do jogo na memoria
    inline constexpr const char* game_module = "ROBRUN-Win64-Shipping.exe";

    // ponteiro para o local player / pawn
    inline uintptr_t local_player   = 0x0;      // TODO

    // ponteiro para a entity list / actor array
    inline uintptr_t entity_list    = 0x0;      // TODO

    // view matrix (4x4 float, row-major)
    inline uintptr_t view_matrix    = 0x0;      // TODO

    // offsets internos dentro do player struct
    inline uintptr_t player_pos     = 0x0;      // TODO
    inline uintptr_t player_team    = 0x0;      // TODO
    inline uintptr_t player_health  = 0x0;      // TODO
    inline uintptr_t player_name    = 0x0;      // TODO
    inline uintptr_t player_bone    = 0x0;      // TODO (head)

    // tamanho da entity list (maximo de iteracao)
    inline int max_entities = 512;

} // namespace offsets
