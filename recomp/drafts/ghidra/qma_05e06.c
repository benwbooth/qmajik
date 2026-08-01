/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_1c36 at 141d:1c36
 * Census entries: 0C2D:1C36
 */


/* WARNING: Removing unreachable block (ram,0x00015e72) */
/* WARNING: Removing unreachable block (ram,0x00015e78) */

void FUN_141d_1c36(undefined2 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int *piVar3;
  int local_4;
  
  iVar1 = FUN_174e_0573(0x14,0x4fe3);
  if ((iVar1 < 8) && (iVar1 = FUN_3bd6_2237((int)param_2,param_2._2_2_), 0x1b < iVar1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(1000,(char *)s_broad_sword_50ae_43a2 + 5);
  }
  FUN_4874_048f();
  FUN_141d_2648(*(undefined2 *)((int)param_2 + 8),*(undefined2 *)((int)param_2 + 10),0x89);
  iVar1 = FUN_141d_19e1((int)param_2,param_2._2_2_);
  if (iVar1 == 0) {
    FUN_141d_153a(*(undefined1 *)((int)param_2 + 0x2b),*(undefined1 *)((int)param_2 + 0x2c),0,
                  DAT_5057_011c,*(undefined1 *)((int)param_2 + 0x2e));
  }
  FUN_2de8_2d71((int)param_2,param_2._2_2_);
  FUN_1000_11c6((((uint)*(byte *)((int)param_2 + 0x2b) - DAT_5057_0114) + 1) * DAT_6194_098b,
                (((uint)*(byte *)((int)param_2 + 0x2c) - DAT_5057_0116) + 1) * DAT_6194_09a3);
  iVar1 = FUN_141d_19e1((int)param_2,param_2._2_2_);
  if (iVar1 != 0) {
    while (iVar1 = FUN_4fde_000f(1), iVar1 == 0) {
      FUN_1000_11c6((((uint)*(byte *)((int)param_2 + 0x2b) - DAT_5057_0114) + 1) * DAT_6194_098b,
                    (((uint)*(byte *)((int)param_2 + 0x2c) - DAT_5057_0116) + 1) * DAT_6194_09a3);
      FUN_1000_16bc((((uint)*(byte *)((int)param_2 + 0x2b) - DAT_5057_0114) + 1) * DAT_6194_098b,
                    (((uint)*(byte *)((int)param_2 + 0x2c) - DAT_5057_0116) + 1) * DAT_6194_09a3,
                    DAT_5057_0110,DAT_5057_0112,0);
      for (local_4 = 0; local_4 < DAT_6194_0010; local_4 = local_4 + 1) {
      }
      FUN_1000_11c6((((uint)*(byte *)((int)param_2 + 0x2b) - DAT_5057_0114) + 1) * DAT_6194_098b,
                    (((uint)*(byte *)((int)param_2 + 0x2c) - DAT_5057_0116) + 1) * DAT_6194_09a3);
      DAT_5057_0060 =
           *(char *)((int)DAT_5057_013b + (uint)*(byte *)((int)param_2 + 0x2b) * 100 +
                    (uint)*(byte *)((int)param_2 + 0x2c) * 2);
      if (DAT_5057_0060 != ' ') {
        FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
      }
      for (local_4 = 0; local_4 < DAT_6194_0012; local_4 = local_4 + 1) {
      }
    }
  }
  iVar1 = FUN_141d_3114();
  iVar2 = 0x36;
  piVar3 = (int *)0x1eb9;
  do {
    if (iVar1 == *piVar3) {
                    /* WARNING: Could not recover jumptable at 0x00016085. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      (*(code *)piVar3[0x36])();
      return;
    }
    piVar3 = piVar3 + 1;
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x456,(char *)s_broad_sword_50ae_43a2 + 5);
}

