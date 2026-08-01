/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_388c at 174e:388c
 * Census entries: 0F5E:388C
 */


undefined2 __cdecl16far FUN_174e_388c(void)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  
  uVar6 = 0x4fe3;
  for (iVar5 = 0; iVar5 < DAT_5057_0120 + 10; iVar5 = iVar5 + 1) {
    iVar1 = FUN_174e_0573(0x60,uVar6);
    iVar2 = FUN_174e_0573(0x2e);
    iVar3 = FUN_174e_0573(0x60);
    iVar4 = FUN_174e_0573(0x2e);
    FUN_174e_0664(iVar1 + 1,iVar2 + 1,iVar3 + 1,iVar4 + 1,0);
  }
  FUN_174e_220a();
  return 0;
}

