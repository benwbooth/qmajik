/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_0532 at 4874:0532
 * Census entries: 4084:0532
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined1 * __cdecl16far FUN_4874_0532(undefined1 *param_1)

{
  undefined2 uVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  int iVar5;
  undefined1 local_6;
  
  uVar1 = FUN_1000_1216(0x4fe3);
  iVar5 = 0;
  *param_1 = 0;
  do {
    iVar2 = FUN_1000_120b();
    iVar3 = FUN_141d_3114();
    if (iVar3 == 8) {
      iVar5 = iVar5 + -1;
      if (iVar5 < 0) {
        iVar5 = 0;
      }
      else {
        FUN_1000_11c6((iVar2 - DAT_6194_0995) + 1,uVar1);
        uVar4 = FUN_1000_120b(uVar1,DAT_5057_0100,_DAT_5057_0102,0);
        FUN_1000_16bc(uVar4);
        DAT_509f_0014 = DAT_509f_0014 + -1;
      }
    }
    else {
      uVar4 = (undefined2)((ulong)param_1 >> 0x10);
      if ((iVar3 == 0xd) || (iVar3 == 0x1b)) {
        ((undefined1 *)param_1)[iVar5] = 0;
      }
      else {
        local_6 = (undefined1)iVar3;
        ((undefined1 *)param_1)[iVar5] = local_6;
        iVar5 = iVar5 + 1;
        DAT_5057_0060 = local_6;
        FUN_4625_0e55(DAT_6194_099d,iVar2,uVar1,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
        FUN_1000_11c6(DAT_6194_0995 + iVar2 + -1,uVar1);
        DAT_509f_0014 = DAT_509f_0014 + 1;
      }
    }
  } while ((iVar3 != 0x1b) && (iVar3 != 0xd));
  return (undefined1 *)param_1;
}

