#include <cstdint>
#include <cstdio>

typedef uint8_t u8;
typedef int32_t s32;
typedef uint32_t u32;

extern "C" {
u8 fightTrainerAiIsFightOutPokemonNokoriWazaPpHikui(void* trainer, void* outPokemon, u32 idx);
void* fightOutPokemon_GetFightPokemonPtr(void* outPokemon);
u8 fightTrainerAiGetFightPokemonWazaMaxPp(void* trainer, void* fightPokemon, u32 idx);
u8 fightSeqGuardCheck(u8 arg, s32 flag);
void* fightSeq_GetWazaSeqPtr_u8(u8 idx);
extern u8* _wazaSeqAdrs;
void* PortXD_GameAddressIfKnown(uint32_t gcAddress, uint32_t* size);
}

extern "C" u8 PortXD_AiOutPpLow(void* trainer, void* outPokemon, u32 idx) {
  void* p = fightOutPokemon_GetFightPokemonPtr(outPokemon);
  if (fightTrainerAiGetFightPokemonWazaMaxPp(trainer, p, idx) == 0) {
    static bool said = false;
    if (!said) {
      said = true;
      std::fprintf(stderr, "[battle] AI PP check on a move slot with max PP 0: answered as the GameCube does (PP low)\n");
    }
    return 1;
  }
  return fightTrainerAiIsFightOutPokemonNokoriWazaPpHikui(trainer, outPokemon, idx);
}

static bool sUnusedJump = false;

extern "C" u8 PortXD_CondChgGuardCheck(u32 arg, u32 flag) {
  sUnusedJump = true;
  const u8 r = fightSeqGuardCheck(static_cast<u8>(arg), static_cast<s32>(flag));
  sUnusedJump = false;
  return r;
}

extern "C" void* PortXD_WazaSeqPtrU8(u8 idx) {
  if (sUnusedJump) {
    const u8* at = _wazaSeqAdrs + idx;
    const uint32_t gc = (uint32_t(at[0]) << 24) | (uint32_t(at[1]) << 16) | (uint32_t(at[2]) << 8) | at[3];
    uint32_t size = 0;
    void* pc = PortXD_GameAddressIfKnown(gc, &size);
    if (pc == nullptr && gc != 0) {
      std::fprintf(stderr, "[battle] stat change against a protected target: the unused jump %08X is not followed (the game replaces it)\n",
                   gc);
    }
    return pc;
  }
  return fightSeq_GetWazaSeqPtr_u8(idx);
}
