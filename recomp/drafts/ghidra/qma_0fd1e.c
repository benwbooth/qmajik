/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_089e at 1f48:089e
 * Census entries: 1758:089E
 */


/* WARNING: Unable to track spacebase fully for stack */

char * FUN_1f48_089e(undefined2 param_1,undefined2 param_2,int param_3)

{
  code *pcVar1;
  char cVar2;
  char *pcVar3;
  uint uVar4;
  int iVar5;
  undefined2 in_CX;
  undefined1 uVar6;
  undefined2 extraout_DX;
  undefined2 extraout_DX_00;
  int in_DX;
  undefined1 *puVar7;
  undefined1 *puVar8;
  undefined1 *puVar9;
  undefined1 *puVar10;
  undefined1 *puVar11;
  undefined1 *puVar12;
  undefined1 *puVar13;
  int unaff_SI;
  int iVar14;
  int unaff_DI;
  undefined2 uVar15;
  undefined2 uVar16;
  
  uVar6 = (undefined1)((uint)in_CX >> 8);
  uVar15 = 0x1f48;
  uVar16 = 0x4fe3;
  if (param_3 == 1) {
    do {
      do {
        uVar6 = 0;
        uVar15 = 0x174e;
        iVar5 = FUN_174e_0573(0x16,uVar16);
      } while (iVar5 == 2);
    } while (iVar5 == 0x12);
  }
  uRam000509fa = 0x200;
  uVar16 = CONCAT11(uVar6,4);
  if (&stack0xfffe <= (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x1c) {
    pcVar3 = (char *)FUN_1000_01aa();
    return pcVar3;
  }
  iRam00055dd9 = in_DX + 0x21;
  iVar5 = iRam00055dd9 - iRam00055dcb;
  pcVar1 = (code *)swi(0x21);
  iRam00055ddd = iRam00055dd9;
  (*pcVar1)();
  iVar14 = unaff_DI << ((byte)uVar16 & 0x1f);
  *(undefined2 *)(iVar14 + -2) = uVar15;
  pcVar1 = pcRam00056484;
  puVar7 = (undefined1 *)(iVar14 + -4);
  *(undefined2 *)(iVar14 + -4) = 0xc9;
  (*pcVar1)();
  *(undefined2 *)(puVar7 + -2) = 0x1000;
  puVar8 = puVar7 + -4;
  *(undefined2 *)(puVar7 + -4) = 0xce;
  FUN_1000_3da8();
  *(undefined2 *)(puVar8 + -2) = 0x1000;
  *(undefined2 *)(puVar8 + -4) = 0xd3;
  FUN_1000_3ea6();
  pcVar1 = (code *)swi(0x1a);
  (*pcVar1)();
  uRam00055dd3 = extraout_DX_00;
  uRam00055dd5 = uVar16;
  *(undefined2 *)(puVar8 + -2) = 0x1000;
  pcVar1 = pcRam00056488;
  puVar9 = puVar8 + -4;
  *(undefined2 *)(puVar8 + -4) = 0xe4;
  (*pcVar1)();
  *(undefined2 *)(puVar9 + -2) = uRam00055dc3;
  *(undefined2 *)(puVar9 + -4) = uRam00055dc1;
  *(undefined2 *)(puVar9 + -6) = uRam00055dbf;
  *(undefined2 *)(puVar9 + -8) = uRam00055dbd;
  *(undefined2 *)(puVar9 + -10) = uRam00055dbb;
  *(undefined2 *)(puVar9 + -0xc) = 0x1000;
  puVar10 = puVar9 + -0xe;
  *(undefined2 *)(puVar9 + -0xe) = 0xfd;
  uVar15 = FUN_141d_0003();
  *(undefined2 *)(puVar10 + -2) = uVar15;
  *(undefined2 *)(puVar10 + -4) = 0x141d;
  *(undefined2 *)(puVar10 + -6) = 0x103;
  FUN_4c30_0016();
  *(undefined2 *)(puVar10 + -4) = 0x1000;
  *(undefined2 *)(puVar10 + -6) = 0x10d;
  FUN_1000_0168();
  *(undefined2 *)(puVar10 + -4) = 0x1000;
  pcVar1 = pcRam00000736;
  puVar11 = puVar10 + -6;
  *(undefined2 *)(puVar10 + -6) = 0x112;
  (*pcVar1)();
  pcVar1 = (code *)swi(0x21);
  puVar12 = puVar11;
  (*pcVar1)();
  *(undefined2 *)(puVar12 + -2) = 0x1b9;
  FUN_1000_01a2();
  *(undefined2 *)(puVar12 + -2) = 3;
  *(undefined2 *)(puVar12 + -4) = 0x1000;
  puVar13 = puVar12 + -6;
  *(undefined2 *)(puVar12 + -6) = 0x1c2;
  cVar2 = FUN_1000_0103();
  *(char *)(iVar5 + unaff_SI) = *(char *)(iVar5 + unaff_SI) + cVar2;
  *(undefined1 **)(puVar13 + -2) = puVar11;
  *(int *)(puVar13 + -4) = unaff_SI;
  *(int *)(puVar13 + -6) = iVar14;
  uVar4 = *(uint *)(puVar13 + 2);
  pcVar3 = (char *)&DAT_4fe3_040a;
  uRam0000040a = 0;
  do {
    pcVar3 = pcVar3 + -1;
    *pcVar3 = (char)((ulong)uVar4 % 10) + '0';
    uVar4 = uVar4 / 10;
  } while (uVar4 != 0);
  return pcVar3;
}

