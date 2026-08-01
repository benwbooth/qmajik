/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_09c0 at 31b3:09c0
 * Census entries: 29C3:09C0
 */


undefined2 __cdecl16far FUN_31b3_09c0(undefined4 param_1,undefined4 param_2)

{
  char *pcVar1;
  int iVar2;
  int in_DX;
  int iVar3;
  int iVar4;
  
  iVar4 = (int)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  iVar2 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),0x86,0x4fe3);
  if (in_DX != 0 || iVar2 != 0) {
    FUN_141d_2a22(iVar3,iVar4,iVar2,in_DX);
  }
  iVar2 = *(int *)((int)param_2 + 0x12) / 10 + 1;
  do {
    if ((iVar2 == 0) ||
       (*(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x19) <=
        *(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x18))) {
      do {
        if ((iVar2 == 0) ||
           (*(byte *)*(undefined4 *)(iVar3 + 0x14) <=
            *(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 6))) {
          while ((iVar2 != 0 &&
                 (*(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 7) <
                  *(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 1)))) {
            pcVar1 = (char *)((int)*(undefined4 *)(iVar3 + 0x14) + 7);
            *pcVar1 = *pcVar1 + '\x01';
            iVar2 = iVar2 + -1;
            if ((DAT_5057_0145 == iVar4) && (DAT_5057_0143 == iVar3)) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x127,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
            }
          }
          return 0;
        }
        pcVar1 = (char *)((int)*(undefined4 *)(iVar3 + 0x14) + 6);
        *pcVar1 = *pcVar1 + '\x01';
        iVar2 = iVar2 + -1;
      } while ((DAT_5057_0145 != iVar4) || (DAT_5057_0143 != iVar3));
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x116,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    pcVar1 = (char *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x19);
    *pcVar1 = *pcVar1 + -1;
    iVar2 = iVar2 + -1;
  } while ((DAT_5057_0145 != iVar4) || (DAT_5057_0143 != iVar3));
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x107,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

