/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_0638 at 4874:0638
 * Census entries: 4084:0638
 */


int __cdecl16far FUN_4874_0638(void)

{
  undefined2 uVar1;
  undefined2 uVar2;
  int iVar3;
  undefined1 local_4;
  
  uVar1 = FUN_1000_1216(0x4fe3);
  uVar2 = FUN_1000_120b();
  iVar3 = FUN_141d_3114();
  if (iVar3 != 0x1b) {
    local_4 = (undefined1)iVar3;
    DAT_5057_0060 = local_4;
    FUN_4625_0e55(DAT_6194_099d,uVar2,uVar1,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
  }
  return iVar3;
}

