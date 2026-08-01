/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2976 at 31b3:2976
 * Census entries: 29C3:2976
 */


void FUN_31b3_2976(undefined2 param_1,undefined2 param_2,undefined2 param_3,undefined4 param_4)

{
  int iVar1;
  undefined2 in_DX;
  undefined2 uVar2;
  undefined2 uVar3;
  
  uVar3 = (undefined2)((ulong)param_4 >> 0x10);
  iVar1 = FUN_1d01_117a(param_2,param_3,0x4c,0,*(undefined2 *)((int)param_4 + 0x12),0x3ff,0xa4,
                        0x4fe3);
  *(undefined2 *)(iVar1 + 0xc) = 1;
  uVar2 = in_DX;
  uVar3 = FUN_31b3_00f9(0x4c,0,*(undefined2 *)((int)param_4 + 0x12),0x402,0x39);
  FUN_31b3_01cb(iVar1,in_DX,uVar3,uVar2);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x579,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

