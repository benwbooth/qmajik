/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_08aa at 4874:08aa
 * Census entries: 4084:08AA
 */


undefined2 __cdecl16far FUN_4874_08aa(undefined4 param_1)

{
  char *pcVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  for (iVar3 = 0; uVar4 = (undefined2)((ulong)param_1 >> 0x10), iVar2 = (int)param_1,
      *(char *)(iVar2 + iVar3) != '\0'; iVar3 = iVar3 + 1) {
    if (0x40 < *(byte *)(iVar2 + iVar3)) {
      pcVar1 = (char *)s_the_monster_can_see_again_5f81_05c1 + 0x11 + *(byte *)(iVar2 + iVar3);
      if ((int)pcVar1 < 0) {
        pcVar1 = (char *)s_you_must_have_two_potions__5f81_0601 + 0xb + *(byte *)(iVar2 + iVar3);
      }
      *(char *)(iVar2 + iVar3) = (char)pcVar1 + 'A';
    }
  }
  return 0;
}

