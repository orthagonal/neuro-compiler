
optimization_training/runs/xxhash_code_size_compare/candidate.obj:	file format coff-x86-64

Disassembly of section .text:

00000000000006e0 <XXH32_finalize>:
     6e0: 55                           	pushq	%rbp
     6e1: 48 89 e5                     	movq	%rsp, %rbp
     6e4: 53                           	pushq	%rbx
     6e5: 56                           	pushq	%rsi
     6e6: 57                           	pushq	%rdi
     6e7: 41 54                        	pushq	%r12
     6e9: 41 55                        	pushq	%r13
     6eb: 41 56                        	pushq	%r14
     6ed: 41 57                        	pushq	%r15
     6ef: 48 81 ec d8 01 00 00         	subq	$0x1d8, %rsp            # imm = 0x1D8
     6f6: 41 89 cd                     	movl	%ecx, %r13d
     6f9: 49 89 d7                     	movq	%rdx, %r15
     6fc: 4c 89 c6                     	movq	%r8, %rsi
     6ff: 45 89 cc                     	movl	%r9d, %r12d
     702: 49 83 ff 00                  	cmpq	$0x0, %r15
     706: 74 02                        	je	0x70a <XXH32_finalize+0x2a>
     708: eb 24                        	jmp	0x72e <XXH32_finalize+0x4e>
     70a: 41 be 00 00 00 00            	movl	$0x0, %r14d
     710: 49 63 de                     	movslq	%r14d, %rbx
     713: bf 00 00 00 00               	movl	$0x0, %edi
     718: 41 be 01 00 00 00            	movl	$0x1, %r14d
     71e: 48 39 de                     	cmpq	%rbx, %rsi
     721: 89 fb                        	movl	%edi, %ebx
     723: 41 0f 44 de                  	cmovel	%r14d, %ebx
     727: 83 fb 00                     	cmpl	$0x0, %ebx
     72a: 74 10                        	je	0x73c <XXH32_finalize+0x5c>
     72c: eb 10                        	jmp	0x73e <XXH32_finalize+0x5e>
     72e: eb 00                        	jmp	0x730 <XXH32_finalize+0x50>
     730: bf 00 00 00 00               	movl	$0x0, %edi
     735: 83 ff 00                     	cmpl	$0x0, %edi
     738: 74 08                        	je	0x742 <XXH32_finalize+0x62>
     73a: eb 19                        	jmp	0x755 <XXH32_finalize+0x75>
     73c: eb 02                        	jmp	0x740 <XXH32_finalize+0x60>
     73e: eb 00                        	jmp	0x740 <XXH32_finalize+0x60>
     740: eb ee                        	jmp	0x730 <XXH32_finalize+0x50>
     742: bf 0f 00 00 00               	movl	$0xf, %edi
     747: 48 63 df                     	movslq	%edi, %rbx
     74a: 48 89 f7                     	movq	%rsi, %rdi
     74d: 48 21 df                     	andq	%rbx, %rdi
     750: e9 c5 0d 00 00               	jmp	0x151a <XXH32_finalize+0xe3a>
     755: 41 be 0f 00 00 00            	movl	$0xf, %r14d
     75b: 49 63 fe                     	movslq	%r14d, %rdi
     75e: 48 89 f3                     	movq	%rsi, %rbx
     761: 48 21 fb                     	andq	%rdi, %rbx
     764: 48 83 fb 0c                  	cmpq	$0xc, %rbx
     768: 0f 84 05 02 00 00            	je	0x973 <XXH32_finalize+0x293>
     76e: e9 b3 02 00 00               	jmp	0xa26 <XXH32_finalize+0x346>
     773: 41 be 04 00 00 00            	movl	$0x4, %r14d
     779: 49 63 f6                     	movslq	%r14d, %rsi
     77c: 4c 8b 95 18 fe ff ff         	movq	-0x1e8(%rbp), %r10
     783: 49 39 f2                     	cmpq	%rsi, %r10
     786: 73 02                        	jae	0x78a <XXH32_finalize+0xaa>
     788: eb 05                        	jmp	0x78f <XXH32_finalize+0xaf>
     78a: e9 a1 0d 00 00               	jmp	0x1530 <XXH32_finalize+0xe50>
     78f: e9 ea 0d 00 00               	jmp	0x157e <XXH32_finalize+0xe9e>
     794: be 00 00 00 00               	movl	$0x0, %esi
     799: eb 6a                        	jmp	0x805 <XXH32_finalize+0x125>
     79b: 49 89 fe                     	movq	%rdi, %r14
     79e: 4c 89 f1                     	movq	%r14, %rcx
     7a1: 44 89 e2                     	movl	%r12d, %edx
     7a4: e8 00 00 00 00               	callq	0x7a9 <XXH32_finalize+0xc9>
     7a9: 41 89 c2                     	movl	%eax, %r10d
     7ac: 41 bb 3d ae b2 c2            	movl	$0xc2b2ae3d, %r11d      # imm = 0xC2B2AE3D
     7b2: 45 89 d6                     	movl	%r10d, %r14d
     7b5: 45 0f af f3                  	imull	%r11d, %r14d
     7b9: 89 f3                        	movl	%esi, %ebx
     7bb: 44 01 f3                     	addl	%r14d, %ebx
     7be: 41 be 04 00 00 00            	movl	$0x4, %r14d
     7c4: 49 63 f6                     	movslq	%r14d, %rsi
     7c7: 4c 8d 14 37                  	leaq	(%rdi,%rsi), %r10
     7cb: 4c 89 95 60 fe ff ff         	movq	%r10, -0x1a0(%rbp)
     7d2: bf 11 00 00 00               	movl	$0x11, %edi
     7d7: 89 fe                        	movl	%edi, %esi
     7d9: 89 f1                        	movl	%esi, %ecx
     7db: 89 df                        	movl	%ebx, %edi
     7dd: d3 e7                        	shll	%cl, %edi
     7df: be 0f 00 00 00               	movl	$0xf, %esi
     7e4: 41 89 f6                     	movl	%esi, %r14d
     7e7: 44 89 f1                     	movl	%r14d, %ecx
     7ea: 89 de                        	movl	%ebx, %esi
     7ec: d3 ee                        	shrl	%cl, %esi
     7ee: 09 f7                        	orl	%esi, %edi
     7f0: be 2f eb d4 27               	movl	$0x27d4eb2f, %esi       # imm = 0x27D4EB2F
     7f5: 41 89 fa                     	movl	%edi, %r10d
     7f8: 44 0f af d6                  	imull	%esi, %r10d
     7fc: 44 89 95 68 fe ff ff         	movl	%r10d, -0x198(%rbp)
     803: eb 8f                        	jmp	0x794 <XXH32_finalize+0xb4>
     805: be 04 00 00 00               	movl	$0x4, %esi
     80a: 4c 63 f6                     	movslq	%esi, %r14
     80d: 4c 8b 95 20 fe ff ff         	movq	-0x1e0(%rbp), %r10
     814: 4c 89 d6                     	movq	%r10, %rsi
     817: 4c 29 f6                     	subq	%r14, %rsi
     81a: e9 3f 0d 00 00               	jmp	0x155e <XXH32_finalize+0xe7e>
     81f: 41 ba 00 00 00 00            	movl	$0x0, %r10d
     825: 49 63 fa                     	movslq	%r10d, %rdi
     828: 48 39 fe                     	cmpq	%rdi, %rsi
     82b: 77 02                        	ja	0x82f <XXH32_finalize+0x14f>
     82d: eb 05                        	jmp	0x834 <XXH32_finalize+0x154>
     82f: e9 63 0d 00 00               	jmp	0x1597 <XXH32_finalize+0xeb7>
     834: 41 be 0f 00 00 00            	movl	$0xf, %r14d
     83a: 44 89 f6                     	movl	%r14d, %esi
     83d: 44 8b 95 28 fe ff ff         	movl	-0x1d8(%rbp), %r10d
     844: 89 f1                        	movl	%esi, %ecx
     846: 45 89 d6                     	movl	%r10d, %r14d
     849: 41 d3 ee                     	shrl	%cl, %r14d
     84c: 44 8b 95 28 fe ff ff         	movl	-0x1d8(%rbp), %r10d
     853: 45 31 f2                     	xorl	%r14d, %r10d
     856: 44 89 55 90                  	movl	%r10d, -0x70(%rbp)
     85a: bf 77 ca eb 85               	movl	$0x85ebca77, %edi       # imm = 0x85EBCA77
     85f: 44 8b 55 90                  	movl	-0x70(%rbp), %r10d
     863: 44 89 d6                     	movl	%r10d, %esi
     866: 0f af f7                     	imull	%edi, %esi
     869: bf 0d 00 00 00               	movl	$0xd, %edi
     86e: 41 89 fe                     	movl	%edi, %r14d
     871: 44 89 f1                     	movl	%r14d, %ecx
     874: 89 f7                        	movl	%esi, %edi
     876: d3 ef                        	shrl	%cl, %edi
     878: 41 89 f6                     	movl	%esi, %r14d
     87b: 41 31 fe                     	xorl	%edi, %r14d
     87e: be 3d ae b2 c2               	movl	$0xc2b2ae3d, %esi       # imm = 0xC2B2AE3D
     883: 45 89 f2                     	movl	%r14d, %r10d
     886: 44 0f af d6                  	imull	%esi, %r10d
     88a: 44 89 55 90                  	movl	%r10d, -0x70(%rbp)
     88e: be 10 00 00 00               	movl	$0x10, %esi
     893: 89 f7                        	movl	%esi, %edi
     895: 44 8b 55 90                  	movl	-0x70(%rbp), %r10d
     899: 89 f9                        	movl	%edi, %ecx
     89b: 45 89 d6                     	movl	%r10d, %r14d
     89e: 41 d3 ee                     	shrl	%cl, %r14d
     8a1: 44 8b 55 90                  	movl	-0x70(%rbp), %r10d
     8a5: 44 89 d6                     	movl	%r10d, %esi
     8a8: 44 31 f6                     	xorl	%r14d, %esi
     8ab: 89 f0                        	movl	%esi, %eax
     8ad: e9 54 0c 00 00               	jmp	0x1506 <XXH32_finalize+0xe26>
     8b2: bf 00 00 00 00               	movl	$0x0, %edi
     8b7: e9 89 00 00 00               	jmp	0x945 <XXH32_finalize+0x265>
     8bc: 41 ba 01 00 00 00            	movl	$0x1, %r10d
     8c2: 49 63 fa                     	movslq	%r10d, %rdi
     8c5: 4c 8b 95 38 fe ff ff         	movq	-0x1c8(%rbp), %r10
     8cc: 4d 8d 14 3a                  	leaq	(%r10,%rdi), %r10
     8d0: 4c 89 95 70 fe ff ff         	movq	%r10, -0x190(%rbp)
     8d7: 4c 8b 95 38 fe ff ff         	movq	-0x1c8(%rbp), %r10
     8de: 45 8a 12                     	movb	(%r10), %r10b
     8e1: 44 88 95 78 fe ff ff         	movb	%r10b, -0x188(%rbp)
     8e8: 44 8a 95 78 fe ff ff         	movb	-0x188(%rbp), %r10b
     8ef: 41 0f b6 fa                  	movzbl	%r10b, %edi
     8f3: 41 bb b1 67 56 16            	movl	$0x165667b1, %r11d      # imm = 0x165667B1
     8f9: 41 89 f8                     	movl	%edi, %r8d
     8fc: 45 0f af c3                  	imull	%r11d, %r8d
     900: 44 8b 95 30 fe ff ff         	movl	-0x1d0(%rbp), %r10d
     907: 44 89 d7                     	movl	%r10d, %edi
     90a: 44 01 c7                     	addl	%r8d, %edi
     90d: 41 ba 0b 00 00 00            	movl	$0xb, %r10d
     913: 44 89 d3                     	movl	%r10d, %ebx
     916: 89 d9                        	movl	%ebx, %ecx
     918: 41 89 fc                     	movl	%edi, %r12d
     91b: 41 d3 e4                     	shll	%cl, %r12d
     91e: 41 ba 15 00 00 00            	movl	$0x15, %r10d
     924: 44 89 d3                     	movl	%r10d, %ebx
     927: 89 d9                        	movl	%ebx, %ecx
     929: 41 89 f8                     	movl	%edi, %r8d
     92c: 41 d3 e8                     	shrl	%cl, %r8d
     92f: 45 89 e1                     	movl	%r12d, %r9d
     932: 45 09 c1                     	orl	%r8d, %r9d
     935: bf b1 79 37 9e               	movl	$0x9e3779b1, %edi       # imm = 0x9E3779B1
     93a: 44 89 ce                     	movl	%r9d, %esi
     93d: 0f af f7                     	imull	%edi, %esi
     940: e9 6d ff ff ff               	jmp	0x8b2 <XXH32_finalize+0x1d2>
     945: 41 ba 01 00 00 00            	movl	$0x1, %r10d
     94b: 49 63 fa                     	movslq	%r10d, %rdi
     94e: 4d 89 f2                     	movq	%r14, %r10
     951: 49 29 fa                     	subq	%rdi, %r10
     954: 4c 89 95 80 fe ff ff         	movq	%r10, -0x180(%rbp)
     95b: e9 6d 0c 00 00               	jmp	0x15cd <XXH32_finalize+0xeed>
     960: bf 00 00 00 00               	movl	$0x0, %edi
     965: 83 ff 00                     	cmpl	$0x0, %edi
     968: 0f 84 91 0b 00 00            	je	0x14ff <XXH32_finalize+0xe1f>
     96e: e9 8e 0b 00 00               	jmp	0x1501 <XXH32_finalize+0xe21>
     973: e9 ef 0c 00 00               	jmp	0x1667 <XXH32_finalize+0xf87>
     978: e9 19 0d 00 00               	jmp	0x1696 <XXH32_finalize+0xfb6>
     97d: e9 38 0d 00 00               	jmp	0x16ba <XXH32_finalize+0xfda>
     982: e9 4d 0d 00 00               	jmp	0x16d4 <XXH32_finalize+0xff4>
     987: e9 77 0d 00 00               	jmp	0x1703 <XXH32_finalize+0x1023>
     98c: e9 96 0d 00 00               	jmp	0x1727 <XXH32_finalize+0x1047>
     991: e9 d1 0d 00 00               	jmp	0x1767 <XXH32_finalize+0x1087>
     996: e9 fb 0d 00 00               	jmp	0x1796 <XXH32_finalize+0x10b6>
     99b: e9 24 0e 00 00               	jmp	0x17c4 <XXH32_finalize+0x10e4>
     9a0: e9 76 0e 00 00               	jmp	0x181b <XXH32_finalize+0x113b>
     9a5: e9 9a 0e 00 00               	jmp	0x1844 <XXH32_finalize+0x1164>
     9aa: e9 b9 0e 00 00               	jmp	0x1868 <XXH32_finalize+0x1188>
     9af: e9 d8 0e 00 00               	jmp	0x188c <XXH32_finalize+0x11ac>
     9b4: e9 f3 0e 00 00               	jmp	0x18ac <XXH32_finalize+0x11cc>
     9b9: e9 14 0f 00 00               	jmp	0x18d2 <XXH32_finalize+0x11f2>
     9be: 41 be 0f 00 00 00            	movl	$0xf, %r14d
     9c4: 44 89 f6                     	movl	%r14d, %esi
     9c7: 89 f1                        	movl	%esi, %ecx
     9c9: 41 89 fe                     	movl	%edi, %r14d
     9cc: 41 d3 ee                     	shrl	%cl, %r14d
     9cf: 44 31 f7                     	xorl	%r14d, %edi
     9d2: be 77 ca eb 85               	movl	$0x85ebca77, %esi       # imm = 0x85EBCA77
     9d7: 41 89 fe                     	movl	%edi, %r14d
     9da: 44 0f af f6                  	imull	%esi, %r14d
     9de: be 0d 00 00 00               	movl	$0xd, %esi
     9e3: 89 f7                        	movl	%esi, %edi
     9e5: 89 f9                        	movl	%edi, %ecx
     9e7: 44 89 f6                     	movl	%r14d, %esi
     9ea: d3 ee                        	shrl	%cl, %esi
     9ec: 44 89 f7                     	movl	%r14d, %edi
     9ef: 31 f7                        	xorl	%esi, %edi
     9f1: 41 be 3d ae b2 c2            	movl	$0xc2b2ae3d, %r14d      # imm = 0xC2B2AE3D
     9f7: 41 89 fa                     	movl	%edi, %r10d
     9fa: 45 0f af d6                  	imull	%r14d, %r10d
     9fe: 44 89 55 a0                  	movl	%r10d, -0x60(%rbp)
     a02: 41 be 10 00 00 00            	movl	$0x10, %r14d
     a08: 44 89 f7                     	movl	%r14d, %edi
     a0b: 44 8b 55 a0                  	movl	-0x60(%rbp), %r10d
     a0f: 89 f9                        	movl	%edi, %ecx
     a11: 44 89 d6                     	movl	%r10d, %esi
     a14: d3 ee                        	shrl	%cl, %esi
     a16: 44 8b 55 a0                  	movl	-0x60(%rbp), %r10d
     a1a: 44 89 d7                     	movl	%r10d, %edi
     a1d: 31 f7                        	xorl	%esi, %edi
     a1f: 89 f8                        	movl	%edi, %eax
     a21: e9 e0 0a 00 00               	jmp	0x1506 <XXH32_finalize+0xe26>
     a26: 48 83 fb 08                  	cmpq	$0x8, %rbx
     a2a: 0f 84 b6 0b 00 00            	je	0x15e6 <XXH32_finalize+0xf06>
     a30: eb 00                        	jmp	0xa32 <XXH32_finalize+0x352>
     a32: 48 83 fb 04                  	cmpq	$0x4, %rbx
     a36: 0f 84 b5 0b 00 00            	je	0x15f1 <XXH32_finalize+0xf11>
     a3c: eb 00                        	jmp	0xa3e <XXH32_finalize+0x35e>
     a3e: 48 83 fb 0d                  	cmpq	$0xd, %rbx
     a42: 0f 84 3a ff ff ff            	je	0x982 <XXH32_finalize+0x2a2>
     a48: eb 00                        	jmp	0xa4a <XXH32_finalize+0x36a>
     a4a: 48 83 fb 09                  	cmpq	$0x9, %rbx
     a4e: 0f 84 a8 0b 00 00            	je	0x15fc <XXH32_finalize+0xf1c>
     a54: eb 00                        	jmp	0xa56 <XXH32_finalize+0x376>
     a56: 48 83 fb 05                  	cmpq	$0x5, %rbx
     a5a: 0f 84 a7 0b 00 00            	je	0x1607 <XXH32_finalize+0xf27>
     a60: eb 00                        	jmp	0xa62 <XXH32_finalize+0x382>
     a62: 48 83 fb 0e                  	cmpq	$0xe, %rbx
     a66: 0f 84 25 ff ff ff            	je	0x991 <XXH32_finalize+0x2b1>
     a6c: eb 00                        	jmp	0xa6e <XXH32_finalize+0x38e>
     a6e: 48 83 fb 0a                  	cmpq	$0xa, %rbx
     a72: 0f 84 9a 0b 00 00            	je	0x1612 <XXH32_finalize+0xf32>
     a78: eb 00                        	jmp	0xa7a <XXH32_finalize+0x39a>
     a7a: 48 83 fb 06                  	cmpq	$0x6, %rbx
     a7e: 0f 84 99 0b 00 00            	je	0x161d <XXH32_finalize+0xf3d>
     a84: eb 00                        	jmp	0xa86 <XXH32_finalize+0x3a6>
     a86: 48 83 fb 0f                  	cmpq	$0xf, %rbx
     a8a: 0f 84 10 ff ff ff            	je	0x9a0 <XXH32_finalize+0x2c0>
     a90: eb 00                        	jmp	0xa92 <XXH32_finalize+0x3b2>
     a92: 48 83 fb 0b                  	cmpq	$0xb, %rbx
     a96: 0f 84 8c 0b 00 00            	je	0x1628 <XXH32_finalize+0xf48>
     a9c: eb 00                        	jmp	0xa9e <XXH32_finalize+0x3be>
     a9e: 48 83 fb 07                  	cmpq	$0x7, %rbx
     aa2: 0f 84 8b 0b 00 00            	je	0x1633 <XXH32_finalize+0xf53>
     aa8: eb 00                        	jmp	0xaaa <XXH32_finalize+0x3ca>
     aaa: 48 83 fb 03                  	cmpq	$0x3, %rbx
     aae: 0f 84 8a 0b 00 00            	je	0x163e <XXH32_finalize+0xf5e>
     ab4: eb 00                        	jmp	0xab6 <XXH32_finalize+0x3d6>
     ab6: 48 83 fb 02                  	cmpq	$0x2, %rbx
     aba: 0f 84 89 0b 00 00            	je	0x1649 <XXH32_finalize+0xf69>
     ac0: eb 00                        	jmp	0xac2 <XXH32_finalize+0x3e2>
     ac2: 48 c7 c6 01 00 00 00         	movq	$0x1, %rsi
     ac9: 48 39 f3                     	cmpq	%rsi, %rbx
     acc: 0f 84 82 0b 00 00            	je	0x1654 <XXH32_finalize+0xf74>
     ad2: eb 00                        	jmp	0xad4 <XXH32_finalize+0x3f4>
     ad4: 48 83 fb 00                  	cmpq	$0x0, %rbx
     ad8: 0f 84 81 0b 00 00            	je	0x165f <XXH32_finalize+0xf7f>
     ade: eb 00                        	jmp	0xae0 <XXH32_finalize+0x400>
     ae0: e9 7b fe ff ff               	jmp	0x960 <XXH32_finalize+0x280>
     ae5: bb 00 00 00 00               	movl	$0x0, %ebx
     aea: eb 66                        	jmp	0xb52 <XXH32_finalize+0x472>
     aec: 49 89 ff                     	movq	%rdi, %r15
     aef: 4c 89 f9                     	movq	%r15, %rcx
     af2: 44 89 e2                     	movl	%r12d, %edx
     af5: e8 00 00 00 00               	callq	0xafa <XXH32_finalize+0x41a>
     afa: 89 c3                        	movl	%eax, %ebx
     afc: 41 bf 3d ae b2 c2            	movl	$0xc2b2ae3d, %r15d      # imm = 0xC2B2AE3D
     b02: 41 0f af df                  	imull	%r15d, %ebx
     b06: 41 89 f7                     	movl	%esi, %r15d
     b09: 41 01 df                     	addl	%ebx, %r15d
     b0c: bb 04 00 00 00               	movl	$0x4, %ebx
     b11: 4c 63 f3                     	movslq	%ebx, %r14
     b14: 4e 8d 14 37                  	leaq	(%rdi,%r14), %r10
     b18: 4c 89 95 88 fe ff ff         	movq	%r10, -0x178(%rbp)
     b1f: bb 11 00 00 00               	movl	$0x11, %ebx
     b24: 89 de                        	movl	%ebx, %esi
     b26: 89 f1                        	movl	%esi, %ecx
     b28: 44 89 ff                     	movl	%r15d, %edi
     b2b: d3 e7                        	shll	%cl, %edi
     b2d: be 0f 00 00 00               	movl	$0xf, %esi
     b32: 89 f3                        	movl	%esi, %ebx
     b34: 89 d9                        	movl	%ebx, %ecx
     b36: 41 d3 ef                     	shrl	%cl, %r15d
     b39: 44 09 ff                     	orl	%r15d, %edi
     b3c: 41 be 2f eb d4 27            	movl	$0x27d4eb2f, %r14d      # imm = 0x27D4EB2F
     b42: 41 89 fa                     	movl	%edi, %r10d
     b45: 45 0f af d6                  	imull	%r14d, %r10d
     b49: 44 89 95 90 fe ff ff         	movl	%r10d, -0x170(%rbp)
     b50: eb 93                        	jmp	0xae5 <XXH32_finalize+0x405>
     b52: e9 2d 0b 00 00               	jmp	0x1684 <XXH32_finalize+0xfa4>
     b57: be 00 00 00 00               	movl	$0x0, %esi
     b5c: eb 6f                        	jmp	0xbcd <XXH32_finalize+0x4ed>
     b5e: 48 89 f3                     	movq	%rsi, %rbx
     b61: 48 89 d9                     	movq	%rbx, %rcx
     b64: 44 89 e2                     	movl	%r12d, %edx
     b67: e8 00 00 00 00               	callq	0xb6c <XXH32_finalize+0x48c>
     b6c: 89 85 98 fe ff ff            	movl	%eax, -0x168(%rbp)
     b72: bb 3d ae b2 c2               	movl	$0xc2b2ae3d, %ebx       # imm = 0xC2B2AE3D
     b77: 44 8b 95 98 fe ff ff         	movl	-0x168(%rbp), %r10d
     b7e: 45 89 d7                     	movl	%r10d, %r15d
     b81: 44 0f af fb                  	imull	%ebx, %r15d
     b85: 89 fb                        	movl	%edi, %ebx
     b87: 44 01 fb                     	addl	%r15d, %ebx
     b8a: bf 04 00 00 00               	movl	$0x4, %edi
     b8f: 4c 63 ff                     	movslq	%edi, %r15
     b92: 4e 8d 34 3e                  	leaq	(%rsi,%r15), %r14
     b96: be 11 00 00 00               	movl	$0x11, %esi
     b9b: 89 f7                        	movl	%esi, %edi
     b9d: 89 f9                        	movl	%edi, %ecx
     b9f: 41 89 df                     	movl	%ebx, %r15d
     ba2: 41 d3 e7                     	shll	%cl, %r15d
     ba5: bf 0f 00 00 00               	movl	$0xf, %edi
     baa: 89 fe                        	movl	%edi, %esi
     bac: 89 f1                        	movl	%esi, %ecx
     bae: 89 df                        	movl	%ebx, %edi
     bb0: d3 ef                        	shrl	%cl, %edi
     bb2: 44 89 fb                     	movl	%r15d, %ebx
     bb5: 09 fb                        	orl	%edi, %ebx
     bb7: 41 bf 2f eb d4 27            	movl	$0x27d4eb2f, %r15d      # imm = 0x27D4EB2F
     bbd: 41 89 da                     	movl	%ebx, %r10d
     bc0: 45 0f af d7                  	imull	%r15d, %r10d
     bc4: 44 89 95 a0 fe ff ff         	movl	%r10d, -0x160(%rbp)
     bcb: eb 8a                        	jmp	0xb57 <XXH32_finalize+0x477>
     bcd: e9 da 0a 00 00               	jmp	0x16ac <XXH32_finalize+0xfcc>
     bd2: bf 00 00 00 00               	movl	$0x0, %edi
     bd7: eb 71                        	jmp	0xc4a <XXH32_finalize+0x56a>
     bd9: 48 89 fe                     	movq	%rdi, %rsi
     bdc: 48 89 f1                     	movq	%rsi, %rcx
     bdf: 44 89 e2                     	movl	%r12d, %edx
     be2: e8 00 00 00 00               	callq	0xbe7 <XXH32_finalize+0x507>
     be7: 89 85 a8 fe ff ff            	movl	%eax, -0x158(%rbp)
     bed: be 3d ae b2 c2               	movl	$0xc2b2ae3d, %esi       # imm = 0xC2B2AE3D
     bf2: 44 8b 95 a8 fe ff ff         	movl	-0x158(%rbp), %r10d
     bf9: 44 89 d3                     	movl	%r10d, %ebx
     bfc: 0f af de                     	imull	%esi, %ebx
     bff: 44 89 f6                     	movl	%r14d, %esi
     c02: 01 de                        	addl	%ebx, %esi
     c04: bb 04 00 00 00               	movl	$0x4, %ebx
     c09: 4c 63 f3                     	movslq	%ebx, %r14
     c0c: 4e 8d 3c 37                  	leaq	(%rdi,%r14), %r15
     c10: bf 11 00 00 00               	movl	$0x11, %edi
     c15: 89 fb                        	movl	%edi, %ebx
     c17: 89 d9                        	movl	%ebx, %ecx
     c19: 41 89 f6                     	movl	%esi, %r14d
     c1c: 41 d3 e6                     	shll	%cl, %r14d
     c1f: bb 0f 00 00 00               	movl	$0xf, %ebx
     c24: 89 df                        	movl	%ebx, %edi
     c26: 89 f9                        	movl	%edi, %ecx
     c28: 41 89 f0                     	movl	%esi, %r8d
     c2b: 41 d3 e8                     	shrl	%cl, %r8d
     c2e: 44 89 f3                     	movl	%r14d, %ebx
     c31: 44 09 c3                     	orl	%r8d, %ebx
     c34: 41 be 2f eb d4 27            	movl	$0x27d4eb2f, %r14d      # imm = 0x27D4EB2F
     c3a: 41 89 da                     	movl	%ebx, %r10d
     c3d: 45 0f af d6                  	imull	%r14d, %r10d
     c41: 44 89 95 b0 fe ff ff         	movl	%r10d, -0x150(%rbp)
     c48: eb 88                        	jmp	0xbd2 <XXH32_finalize+0x4f2>
     c4a: 41 bf 0f 00 00 00            	movl	$0xf, %r15d
     c50: 45 89 fe                     	movl	%r15d, %r14d
     c53: 44 8b 95 b0 fe ff ff         	movl	-0x150(%rbp), %r10d
     c5a: 44 89 f1                     	movl	%r14d, %ecx
     c5d: 45 89 d7                     	movl	%r10d, %r15d
     c60: 41 d3 ef                     	shrl	%cl, %r15d
     c63: 44 8b 95 b0 fe ff ff         	movl	-0x150(%rbp), %r10d
     c6a: 44 89 d3                     	movl	%r10d, %ebx
     c6d: 44 31 fb                     	xorl	%r15d, %ebx
     c70: be 77 ca eb 85               	movl	$0x85ebca77, %esi       # imm = 0x85EBCA77
     c75: 0f af de                     	imull	%esi, %ebx
     c78: 41 be 0d 00 00 00            	movl	$0xd, %r14d
     c7e: 45 89 f7                     	movl	%r14d, %r15d
     c81: 44 89 f9                     	movl	%r15d, %ecx
     c84: 41 89 de                     	movl	%ebx, %r14d
     c87: 41 d3 ee                     	shrl	%cl, %r14d
     c8a: 41 89 df                     	movl	%ebx, %r15d
     c8d: 45 31 f7                     	xorl	%r14d, %r15d
     c90: bb 3d ae b2 c2               	movl	$0xc2b2ae3d, %ebx       # imm = 0xC2B2AE3D
     c95: 44 89 fe                     	movl	%r15d, %esi
     c98: 0f af f3                     	imull	%ebx, %esi
     c9b: bf 10 00 00 00               	movl	$0x10, %edi
     ca0: 41 89 ff                     	movl	%edi, %r15d
     ca3: 44 89 f9                     	movl	%r15d, %ecx
     ca6: 41 89 f6                     	movl	%esi, %r14d
     ca9: 41 d3 ee                     	shrl	%cl, %r14d
     cac: 44 31 f6                     	xorl	%r14d, %esi
     caf: 89 f0                        	movl	%esi, %eax
     cb1: e9 50 08 00 00               	jmp	0x1506 <XXH32_finalize+0xe26>
     cb6: bb 00 00 00 00               	movl	$0x0, %ebx
     cbb: eb 67                        	jmp	0xd24 <XXH32_finalize+0x644>
     cbd: 4d 89 f7                     	movq	%r14, %r15
     cc0: 4c 89 f9                     	movq	%r15, %rcx
     cc3: 44 89 e2                     	movl	%r12d, %edx
     cc6: e8 00 00 00 00               	callq	0xccb <XXH32_finalize+0x5eb>
     ccb: 89 c7                        	movl	%eax, %edi
     ccd: 41 bf 3d ae b2 c2            	movl	$0xc2b2ae3d, %r15d      # imm = 0xC2B2AE3D
     cd3: 41 0f af ff                  	imull	%r15d, %edi
     cd7: 41 89 f7                     	movl	%esi, %r15d
     cda: 41 01 ff                     	addl	%edi, %r15d
     cdd: bf 04 00 00 00               	movl	$0x4, %edi
     ce2: 48 63 df                     	movslq	%edi, %rbx
     ce5: 4d 8d 14 1e                  	leaq	(%r14,%rbx), %r10
     ce9: 4c 89 95 b8 fe ff ff         	movq	%r10, -0x148(%rbp)
     cf0: bb 11 00 00 00               	movl	$0x11, %ebx
     cf5: 89 de                        	movl	%ebx, %esi
     cf7: 89 f1                        	movl	%esi, %ecx
     cf9: 44 89 ff                     	movl	%r15d, %edi
     cfc: d3 e7                        	shll	%cl, %edi
     cfe: be 0f 00 00 00               	movl	$0xf, %esi
     d03: 89 f3                        	movl	%esi, %ebx
     d05: 89 d9                        	movl	%ebx, %ecx
     d07: 44 89 fe                     	movl	%r15d, %esi
     d0a: d3 ee                        	shrl	%cl, %esi
     d0c: 09 f7                        	orl	%esi, %edi
     d0e: 41 be 2f eb d4 27            	movl	$0x27d4eb2f, %r14d      # imm = 0x27D4EB2F
     d14: 41 89 fa                     	movl	%edi, %r10d
     d17: 45 0f af d6                  	imull	%r14d, %r10d
     d1b: 44 89 95 c0 fe ff ff         	movl	%r10d, -0x140(%rbp)
     d22: eb 92                        	jmp	0xcb6 <XXH32_finalize+0x5d6>
     d24: e9 c8 09 00 00               	jmp	0x16f1 <XXH32_finalize+0x1011>
     d29: be 00 00 00 00               	movl	$0x0, %esi
     d2e: eb 5f                        	jmp	0xd8f <XXH32_finalize+0x6af>
     d30: 4c 89 fb                     	movq	%r15, %rbx
     d33: 48 89 d9                     	movq	%rbx, %rcx
     d36: 44 89 e2                     	movl	%r12d, %edx
     d39: e8 00 00 00 00               	callq	0xd3e <XXH32_finalize+0x65e>
     d3e: 89 c7                        	movl	%eax, %edi
     d40: bb 3d ae b2 c2               	movl	$0xc2b2ae3d, %ebx       # imm = 0xC2B2AE3D
     d45: 0f af fb                     	imull	%ebx, %edi
     d48: 89 f3                        	movl	%esi, %ebx
     d4a: 01 fb                        	addl	%edi, %ebx
     d4c: bf 04 00 00 00               	movl	$0x4, %edi
     d51: 48 63 f7                     	movslq	%edi, %rsi
     d54: 4d 8d 34 37                  	leaq	(%r15,%rsi), %r14
     d58: be 11 00 00 00               	movl	$0x11, %esi
     d5d: 89 f7                        	movl	%esi, %edi
     d5f: 89 f9                        	movl	%edi, %ecx
     d61: 41 89 df                     	movl	%ebx, %r15d
     d64: 41 d3 e7                     	shll	%cl, %r15d
     d67: bf 0f 00 00 00               	movl	$0xf, %edi
     d6c: 89 fe                        	movl	%edi, %esi
     d6e: 89 f1                        	movl	%esi, %ecx
     d70: 89 df                        	movl	%ebx, %edi
     d72: d3 ef                        	shrl	%cl, %edi
     d74: 44 89 fb                     	movl	%r15d, %ebx
     d77: 09 fb                        	orl	%edi, %ebx
     d79: 41 bf 2f eb d4 27            	movl	$0x27d4eb2f, %r15d      # imm = 0x27D4EB2F
     d7f: 41 89 da                     	movl	%ebx, %r10d
     d82: 45 0f af d7                  	imull	%r15d, %r10d
     d86: 44 89 95 c8 fe ff ff         	movl	%r10d, -0x138(%rbp)
     d8d: eb 9a                        	jmp	0xd29 <XXH32_finalize+0x649>
     d8f: e9 85 09 00 00               	jmp	0x1719 <XXH32_finalize+0x1039>
     d94: bf 00 00 00 00               	movl	$0x0, %edi
     d99: eb 68                        	jmp	0xe03 <XXH32_finalize+0x723>
     d9b: 48 89 de                     	movq	%rbx, %rsi
     d9e: 48 89 f1                     	movq	%rsi, %rcx
     da1: 44 89 e2                     	movl	%r12d, %edx
     da4: e8 00 00 00 00               	callq	0xda9 <XXH32_finalize+0x6c9>
     da9: 41 89 c6                     	movl	%eax, %r14d
     dac: be 3d ae b2 c2               	movl	$0xc2b2ae3d, %esi       # imm = 0xC2B2AE3D
     db1: 44 0f af f6                  	imull	%esi, %r14d
     db5: 44 8b 95 40 fe ff ff         	movl	-0x1c0(%rbp), %r10d
     dbc: 44 89 d6                     	movl	%r10d, %esi
     dbf: 44 01 f6                     	addl	%r14d, %esi
     dc2: bf 04 00 00 00               	movl	$0x4, %edi
     dc7: 4c 63 f7                     	movslq	%edi, %r14
     dca: 4e 8d 3c 33                  	leaq	(%rbx,%r14), %r15
     dce: bf 11 00 00 00               	movl	$0x11, %edi
     dd3: 89 fb                        	movl	%edi, %ebx
     dd5: 89 d9                        	movl	%ebx, %ecx
     dd7: 41 89 f6                     	movl	%esi, %r14d
     dda: 41 d3 e6                     	shll	%cl, %r14d
     ddd: bb 0f 00 00 00               	movl	$0xf, %ebx
     de2: 89 df                        	movl	%ebx, %edi
     de4: 89 f9                        	movl	%edi, %ecx
     de6: d3 ee                        	shrl	%cl, %esi
     de8: 44 89 f3                     	movl	%r14d, %ebx
     deb: 09 f3                        	orl	%esi, %ebx
     ded: 41 be 2f eb d4 27            	movl	$0x27d4eb2f, %r14d      # imm = 0x27D4EB2F
     df3: 41 89 da                     	movl	%ebx, %r10d
     df6: 45 0f af d6                  	imull	%r14d, %r10d
     dfa: 44 89 95 d0 fe ff ff         	movl	%r10d, -0x130(%rbp)
     e01: eb 91                        	jmp	0xd94 <XXH32_finalize+0x6b4>
     e03: e9 43 09 00 00               	jmp	0x174b <XXH32_finalize+0x106b>
     e08: bb 00 00 00 00               	movl	$0x0, %ebx
     e0d: eb 6f                        	jmp	0xe7e <XXH32_finalize+0x79e>
     e0f: 41 bf 01 00 00 00            	movl	$0x1, %r15d
     e15: 49 63 ff                     	movslq	%r15d, %rdi
     e18: 4c 8d 34 3e                  	leaq	(%rsi,%rdi), %r14
     e1c: 44 8a 3e                     	movb	(%rsi), %r15b
     e1f: be b1 67 56 16               	movl	$0x165667b1, %esi       # imm = 0x165667B1
     e24: 41 0f b6 ff                  	movzbl	%r15b, %edi
     e28: 0f af fe                     	imull	%esi, %edi
     e2b: 41 89 da                     	movl	%ebx, %r10d
     e2e: 41 01 fa                     	addl	%edi, %r10d
     e31: 44 89 95 d8 fe ff ff         	movl	%r10d, -0x128(%rbp)
     e38: bb 0b 00 00 00               	movl	$0xb, %ebx
     e3d: 89 de                        	movl	%ebx, %esi
     e3f: 44 8b 95 d8 fe ff ff         	movl	-0x128(%rbp), %r10d
     e46: 89 f1                        	movl	%esi, %ecx
     e48: 44 89 d7                     	movl	%r10d, %edi
     e4b: d3 e7                        	shll	%cl, %edi
     e4d: 41 bf 15 00 00 00            	movl	$0x15, %r15d
     e53: 44 89 fb                     	movl	%r15d, %ebx
     e56: 44 8b 95 d8 fe ff ff         	movl	-0x128(%rbp), %r10d
     e5d: 89 d9                        	movl	%ebx, %ecx
     e5f: 44 89 d6                     	movl	%r10d, %esi
     e62: d3 ee                        	shrl	%cl, %esi
     e64: 89 fb                        	movl	%edi, %ebx
     e66: 09 f3                        	orl	%esi, %ebx
     e68: 41 bf b1 79 37 9e            	movl	$0x9e3779b1, %r15d      # imm = 0x9E3779B1
     e6e: 41 89 da                     	movl	%ebx, %r10d
     e71: 45 0f af d7                  	imull	%r15d, %r10d
     e75: 44 89 95 e0 fe ff ff         	movl	%r10d, -0x120(%rbp)
     e7c: eb 8a                        	jmp	0xe08 <XXH32_finalize+0x728>
     e7e: 41 be 0f 00 00 00            	movl	$0xf, %r14d
     e84: 45 89 f7                     	movl	%r14d, %r15d
     e87: 44 8b 95 e0 fe ff ff         	movl	-0x120(%rbp), %r10d
     e8e: 44 89 f9                     	movl	%r15d, %ecx
     e91: 44 89 d3                     	movl	%r10d, %ebx
     e94: d3 eb                        	shrl	%cl, %ebx
     e96: 44 8b 95 e0 fe ff ff         	movl	-0x120(%rbp), %r10d
     e9d: 44 89 d6                     	movl	%r10d, %esi
     ea0: 31 de                        	xorl	%ebx, %esi
     ea2: bf 77 ca eb 85               	movl	$0x85ebca77, %edi       # imm = 0x85EBCA77
     ea7: 0f af f7                     	imull	%edi, %esi
     eaa: 41 bf 0d 00 00 00            	movl	$0xd, %r15d
     eb0: 45 89 fe                     	movl	%r15d, %r14d
     eb3: 44 89 f1                     	movl	%r14d, %ecx
     eb6: 41 89 f7                     	movl	%esi, %r15d
     eb9: 41 d3 ef                     	shrl	%cl, %r15d
     ebc: 89 f3                        	movl	%esi, %ebx
     ebe: 44 31 fb                     	xorl	%r15d, %ebx
     ec1: be 3d ae b2 c2               	movl	$0xc2b2ae3d, %esi       # imm = 0xC2B2AE3D
     ec6: 0f af de                     	imull	%esi, %ebx
     ec9: 41 be 10 00 00 00            	movl	$0x10, %r14d
     ecf: 45 89 f7                     	movl	%r14d, %r15d
     ed2: 44 89 f9                     	movl	%r15d, %ecx
     ed5: 41 89 de                     	movl	%ebx, %r14d
     ed8: 41 d3 ee                     	shrl	%cl, %r14d
     edb: 44 31 f3                     	xorl	%r14d, %ebx
     ede: 89 d8                        	movl	%ebx, %eax
     ee0: e9 21 06 00 00               	jmp	0x1506 <XXH32_finalize+0xe26>
     ee5: 41 be 00 00 00 00            	movl	$0x0, %r14d
     eeb: e9 93 00 00 00               	jmp	0xf83 <XXH32_finalize+0x8a3>
     ef0: 4c 8b 95 48 fe ff ff         	movq	-0x1b8(%rbp), %r10
     ef7: 4d 89 d6                     	movq	%r10, %r14
     efa: 4c 89 f1                     	movq	%r14, %rcx
     efd: 44 89 e2                     	movl	%r12d, %edx
     f00: e8 00 00 00 00               	callq	0xf05 <XXH32_finalize+0x825>
     f05: 89 c3                        	movl	%eax, %ebx
     f07: 41 bf 3d ae b2 c2            	movl	$0xc2b2ae3d, %r15d      # imm = 0xC2B2AE3D
     f0d: 41 89 de                     	movl	%ebx, %r14d
     f10: 45 0f af f7                  	imull	%r15d, %r14d
     f14: 41 89 f2                     	movl	%esi, %r10d
     f17: 45 01 f2                     	addl	%r14d, %r10d
     f1a: 44 89 95 e8 fe ff ff         	movl	%r10d, -0x118(%rbp)
     f21: bb 04 00 00 00               	movl	$0x4, %ebx
     f26: 48 63 f3                     	movslq	%ebx, %rsi
     f29: 4c 8b 95 48 fe ff ff         	movq	-0x1b8(%rbp), %r10
     f30: 49 8d 3c 32                  	leaq	(%r10,%rsi), %rdi
     f34: 41 be 11 00 00 00            	movl	$0x11, %r14d
     f3a: 45 89 f7                     	movl	%r14d, %r15d
     f3d: 44 8b 95 e8 fe ff ff         	movl	-0x118(%rbp), %r10d
     f44: 44 89 f9                     	movl	%r15d, %ecx
     f47: 44 89 d3                     	movl	%r10d, %ebx
     f4a: d3 e3                        	shll	%cl, %ebx
     f4c: 41 bf 0f 00 00 00            	movl	$0xf, %r15d
     f52: 45 89 fe                     	movl	%r15d, %r14d
     f55: 44 8b 95 e8 fe ff ff         	movl	-0x118(%rbp), %r10d
     f5c: 44 89 f1                     	movl	%r14d, %ecx
     f5f: 45 89 d7                     	movl	%r10d, %r15d
     f62: 41 d3 ef                     	shrl	%cl, %r15d
     f65: 41 89 de                     	movl	%ebx, %r14d
     f68: 45 09 fe                     	orl	%r15d, %r14d
     f6b: be 2f eb d4 27               	movl	$0x27d4eb2f, %esi       # imm = 0x27D4EB2F
     f70: 45 89 f2                     	movl	%r14d, %r10d
     f73: 44 0f af d6                  	imull	%esi, %r10d
     f77: 44 89 95 f0 fe ff ff         	movl	%r10d, -0x110(%rbp)
     f7e: e9 62 ff ff ff               	jmp	0xee5 <XXH32_finalize+0x805>
     f83: e9 00 08 00 00               	jmp	0x1788 <XXH32_finalize+0x10a8>
     f88: 41 bf 00 00 00 00            	movl	$0x0, %r15d
     f8e: eb 71                        	jmp	0x1001 <XXH32_finalize+0x921>
     f90: 49 89 de                     	movq	%rbx, %r14
     f93: 4c 89 f1                     	movq	%r14, %rcx
     f96: 44 89 e2                     	movl	%r12d, %edx
     f99: e8 00 00 00 00               	callq	0xf9e <XXH32_finalize+0x8be>
     f9e: 89 c6                        	movl	%eax, %esi
     fa0: 41 be 3d ae b2 c2            	movl	$0xc2b2ae3d, %r14d      # imm = 0xC2B2AE3D
     fa6: 41 89 f7                     	movl	%esi, %r15d
     fa9: 45 0f af fe                  	imull	%r14d, %r15d
     fad: 41 89 fe                     	movl	%edi, %r14d
     fb0: 45 01 fe                     	addl	%r15d, %r14d
     fb3: be 04 00 00 00               	movl	$0x4, %esi
     fb8: 48 63 fe                     	movslq	%esi, %rdi
     fbb: 4c 8d 14 3b                  	leaq	(%rbx,%rdi), %r10
     fbf: 4c 89 95 f8 fe ff ff         	movq	%r10, -0x108(%rbp)
     fc6: 41 bf 11 00 00 00            	movl	$0x11, %r15d
     fcc: 44 89 fb                     	movl	%r15d, %ebx
     fcf: 89 d9                        	movl	%ebx, %ecx
     fd1: 44 89 f6                     	movl	%r14d, %esi
     fd4: d3 e6                        	shll	%cl, %esi
     fd6: bb 0f 00 00 00               	movl	$0xf, %ebx
     fdb: 41 89 df                     	movl	%ebx, %r15d
     fde: 44 89 f9                     	movl	%r15d, %ecx
     fe1: 44 89 f3                     	movl	%r14d, %ebx
     fe4: d3 eb                        	shrl	%cl, %ebx
     fe6: 41 89 f6                     	movl	%esi, %r14d
     fe9: 41 09 de                     	orl	%ebx, %r14d
     fec: bf 2f eb d4 27               	movl	$0x27d4eb2f, %edi       # imm = 0x27D4EB2F
     ff1: 45 89 f2                     	movl	%r14d, %r10d
     ff4: 44 0f af d7                  	imull	%edi, %r10d
     ff8: 44 89 95 00 ff ff ff         	movl	%r10d, -0x100(%rbp)
     fff: eb 87                        	jmp	0xf88 <XXH32_finalize+0x8a8>
    1001: e9 ac 07 00 00               	jmp	0x17b2 <XXH32_finalize+0x10d2>
    1006: bb 00 00 00 00               	movl	$0x0, %ebx
    100b: eb 6e                        	jmp	0x107b <XXH32_finalize+0x99b>
    100d: 49 89 f7                     	movq	%rsi, %r15
    1010: 4c 89 f9                     	movq	%r15, %rcx
    1013: 44 89 e2                     	movl	%r12d, %edx
    1016: e8 00 00 00 00               	callq	0x101b <XXH32_finalize+0x93b>
    101b: 89 c7                        	movl	%eax, %edi
    101d: 41 bf 3d ae b2 c2            	movl	$0xc2b2ae3d, %r15d      # imm = 0xC2B2AE3D
    1023: 41 89 fe                     	movl	%edi, %r14d
    1026: 45 0f af f7                  	imull	%r15d, %r14d
    102a: 41 89 df                     	movl	%ebx, %r15d
    102d: 45 01 f7                     	addl	%r14d, %r15d
    1030: bf 04 00 00 00               	movl	$0x4, %edi
    1035: 4c 63 f7                     	movslq	%edi, %r14
    1038: 4e 8d 14 36                  	leaq	(%rsi,%r14), %r10
    103c: 4c 89 95 08 ff ff ff         	movq	%r10, -0xf8(%rbp)
    1043: bb 11 00 00 00               	movl	$0x11, %ebx
    1048: 89 de                        	movl	%ebx, %esi
    104a: 89 f1                        	movl	%esi, %ecx
    104c: 44 89 ff                     	movl	%r15d, %edi
    104f: d3 e7                        	shll	%cl, %edi
    1051: be 0f 00 00 00               	movl	$0xf, %esi
    1056: 89 f3                        	movl	%esi, %ebx
    1058: 89 d9                        	movl	%ebx, %ecx
    105a: 44 89 fe                     	movl	%r15d, %esi
    105d: d3 ee                        	shrl	%cl, %esi
    105f: 41 89 ff                     	movl	%edi, %r15d
    1062: 41 09 f7                     	orl	%esi, %r15d
    1065: 41 be 2f eb d4 27            	movl	$0x27d4eb2f, %r14d      # imm = 0x27D4EB2F
    106b: 45 89 fa                     	movl	%r15d, %r10d
    106e: 45 0f af d6                  	imull	%r14d, %r10d
    1072: 44 89 95 10 ff ff ff         	movl	%r10d, -0xf0(%rbp)
    1079: eb 8b                        	jmp	0x1006 <XXH32_finalize+0x926>
    107b: e9 60 07 00 00               	jmp	0x17e0 <XXH32_finalize+0x1100>
    1080: 41 be 00 00 00 00            	movl	$0x0, %r14d
    1086: e9 97 00 00 00               	jmp	0x1122 <XXH32_finalize+0xa42>
    108b: 41 bf 01 00 00 00            	movl	$0x1, %r15d
    1091: 49 63 df                     	movslq	%r15d, %rbx
    1094: 49 8d 34 1e                  	leaq	(%r14,%rbx), %rsi
    1098: 45 8a 16                     	movb	(%r14), %r10b
    109b: 44 88 95 18 ff ff ff         	movb	%r10b, -0xe8(%rbp)
    10a2: 41 bf b1 67 56 16            	movl	$0x165667b1, %r15d      # imm = 0x165667B1
    10a8: 44 8a 95 18 ff ff ff         	movb	-0xe8(%rbp), %r10b
    10af: 41 0f b6 da                  	movzbl	%r10b, %ebx
    10b3: 41 89 de                     	movl	%ebx, %r14d
    10b6: 45 0f af f7                  	imull	%r15d, %r14d
    10ba: 44 8b 95 50 fe ff ff         	movl	-0x1b0(%rbp), %r10d
    10c1: 45 01 f2                     	addl	%r14d, %r10d
    10c4: 44 89 95 20 ff ff ff         	movl	%r10d, -0xe0(%rbp)
    10cb: 41 be 0b 00 00 00            	movl	$0xb, %r14d
    10d1: 45 89 f7                     	movl	%r14d, %r15d
    10d4: 44 8b 95 20 ff ff ff         	movl	-0xe0(%rbp), %r10d
    10db: 44 89 f9                     	movl	%r15d, %ecx
    10de: 44 89 d3                     	movl	%r10d, %ebx
    10e1: d3 e3                        	shll	%cl, %ebx
    10e3: 41 bf 15 00 00 00            	movl	$0x15, %r15d
    10e9: 45 89 fe                     	movl	%r15d, %r14d
    10ec: 44 8b 95 20 ff ff ff         	movl	-0xe0(%rbp), %r10d
    10f3: 44 89 f1                     	movl	%r14d, %ecx
    10f6: 45 89 d7                     	movl	%r10d, %r15d
    10f9: 41 d3 ef                     	shrl	%cl, %r15d
    10fc: 41 89 da                     	movl	%ebx, %r10d
    10ff: 45 09 fa                     	orl	%r15d, %r10d
    1102: 44 89 95 20 ff ff ff         	movl	%r10d, -0xe0(%rbp)
    1109: 41 be b1 79 37 9e            	movl	$0x9e3779b1, %r14d      # imm = 0x9E3779B1
    110f: 44 8b 95 20 ff ff ff         	movl	-0xe0(%rbp), %r10d
    1116: 44 89 d7                     	movl	%r10d, %edi
    1119: 41 0f af fe                  	imull	%r14d, %edi
    111d: e9 5e ff ff ff               	jmp	0x1080 <XXH32_finalize+0x9a0>
    1122: e9 e1 06 00 00               	jmp	0x1808 <XXH32_finalize+0x1128>
    1127: 41 be 00 00 00 00            	movl	$0x0, %r14d
    112d: eb 5f                        	jmp	0x118e <XXH32_finalize+0xaae>
    112f: 41 ba 01 00 00 00            	movl	$0x1, %r10d
    1135: 49 63 fa                     	movslq	%r10d, %rdi
    1138: 4c 8d 3c 3e                  	leaq	(%rsi,%rdi), %r15
    113c: 40 8a 3e                     	movb	(%rsi), %dil
    113f: 40 0f b6 f7                  	movzbl	%dil, %esi
    1143: 41 bb b1 67 56 16            	movl	$0x165667b1, %r11d      # imm = 0x165667B1
    1149: 89 f7                        	movl	%esi, %edi
    114b: 41 0f af fb                  	imull	%r11d, %edi
    114f: 44 89 f6                     	movl	%r14d, %esi
    1152: 01 fe                        	addl	%edi, %esi
    1154: 41 be 0b 00 00 00            	movl	$0xb, %r14d
    115a: 44 89 f7                     	movl	%r14d, %edi
    115d: 89 f9                        	movl	%edi, %ecx
    115f: 41 89 f6                     	movl	%esi, %r14d
    1162: 41 d3 e6                     	shll	%cl, %r14d
    1165: bf 15 00 00 00               	movl	$0x15, %edi
    116a: 41 89 fa                     	movl	%edi, %r10d
    116d: 45 89 d3                     	movl	%r10d, %r11d
    1170: 44 89 d9                     	movl	%r11d, %ecx
    1173: 41 89 f2                     	movl	%esi, %r10d
    1176: 41 d3 ea                     	shrl	%cl, %r10d
    1179: 45 89 d3                     	movl	%r10d, %r11d
    117c: 44 89 f7                     	movl	%r14d, %edi
    117f: 44 09 df                     	orl	%r11d, %edi
    1182: be b1 79 37 9e               	movl	$0x9e3779b1, %esi       # imm = 0x9E3779B1
    1187: 89 fb                        	movl	%edi, %ebx
    1189: 0f af de                     	imull	%esi, %ebx
    118c: eb 99                        	jmp	0x1127 <XXH32_finalize+0xa47>
    118e: 41 bf 0f 00 00 00            	movl	$0xf, %r15d
    1194: 44 89 ff                     	movl	%r15d, %edi
    1197: 89 f9                        	movl	%edi, %ecx
    1199: 89 de                        	movl	%ebx, %esi
    119b: d3 ee                        	shrl	%cl, %esi
    119d: 89 df                        	movl	%ebx, %edi
    119f: 31 f7                        	xorl	%esi, %edi
    11a1: 41 be 77 ca eb 85            	movl	$0x85ebca77, %r14d      # imm = 0x85EBCA77
    11a7: 41 89 fa                     	movl	%edi, %r10d
    11aa: 45 0f af d6                  	imull	%r14d, %r10d
    11ae: 44 89 55 98                  	movl	%r10d, -0x68(%rbp)
    11b2: 41 be 0d 00 00 00            	movl	$0xd, %r14d
    11b8: 45 89 f7                     	movl	%r14d, %r15d
    11bb: 44 8b 55 98                  	movl	-0x68(%rbp), %r10d
    11bf: 44 89 f9                     	movl	%r15d, %ecx
    11c2: 44 89 d3                     	movl	%r10d, %ebx
    11c5: d3 eb                        	shrl	%cl, %ebx
    11c7: 44 8b 55 98                  	movl	-0x68(%rbp), %r10d
    11cb: 44 89 d6                     	movl	%r10d, %esi
    11ce: 31 de                        	xorl	%ebx, %esi
    11d0: bf 3d ae b2 c2               	movl	$0xc2b2ae3d, %edi       # imm = 0xC2B2AE3D
    11d5: 89 f3                        	movl	%esi, %ebx
    11d7: 0f af df                     	imull	%edi, %ebx
    11da: 41 bf 10 00 00 00            	movl	$0x10, %r15d
    11e0: 45 89 fe                     	movl	%r15d, %r14d
    11e3: 44 89 f1                     	movl	%r14d, %ecx
    11e6: 41 89 df                     	movl	%ebx, %r15d
    11e9: 41 d3 ef                     	shrl	%cl, %r15d
    11ec: 89 de                        	movl	%ebx, %esi
    11ee: 44 31 fe                     	xorl	%r15d, %esi
    11f1: 89 f0                        	movl	%esi, %eax
    11f3: e9 0e 03 00 00               	jmp	0x1506 <XXH32_finalize+0xe26>
    11f8: be 00 00 00 00               	movl	$0x0, %esi
    11fd: eb 7e                        	jmp	0x127d <XXH32_finalize+0xb9d>
    11ff: 48 89 de                     	movq	%rbx, %rsi
    1202: 48 89 f1                     	movq	%rsi, %rcx
    1205: 44 89 e2                     	movl	%r12d, %edx
    1208: e8 00 00 00 00               	callq	0x120d <XXH32_finalize+0xb2d>
    120d: 89 c7                        	movl	%eax, %edi
    120f: 41 bb 3d ae b2 c2            	movl	$0xc2b2ae3d, %r11d      # imm = 0xC2B2AE3D
    1215: 89 fe                        	movl	%edi, %esi
    1217: 41 0f af f3                  	imull	%r11d, %esi
    121b: 45 89 fa                     	movl	%r15d, %r10d
    121e: 41 01 f2                     	addl	%esi, %r10d
    1221: 44 89 95 38 ff ff ff         	movl	%r10d, -0xc8(%rbp)
    1228: be 04 00 00 00               	movl	$0x4, %esi
    122d: 4c 63 fe                     	movslq	%esi, %r15
    1230: 4e 8d 34 3b                  	leaq	(%rbx,%r15), %r14
    1234: be 11 00 00 00               	movl	$0x11, %esi
    1239: 89 f7                        	movl	%esi, %edi
    123b: 44 8b 95 38 ff ff ff         	movl	-0xc8(%rbp), %r10d
    1242: 89 f9                        	movl	%edi, %ecx
    1244: 45 89 d7                     	movl	%r10d, %r15d
    1247: 41 d3 e7                     	shll	%cl, %r15d
    124a: bb 0f 00 00 00               	movl	$0xf, %ebx
    124f: 89 de                        	movl	%ebx, %esi
    1251: 44 8b 95 38 ff ff ff         	movl	-0xc8(%rbp), %r10d
    1258: 89 f1                        	movl	%esi, %ecx
    125a: 44 89 d7                     	movl	%r10d, %edi
    125d: d3 ef                        	shrl	%cl, %edi
    125f: 44 89 fb                     	movl	%r15d, %ebx
    1262: 09 fb                        	orl	%edi, %ebx
    1264: 41 bf 2f eb d4 27            	movl	$0x27d4eb2f, %r15d      # imm = 0x27D4EB2F
    126a: 41 89 da                     	movl	%ebx, %r10d
    126d: 45 0f af d7                  	imull	%r15d, %r10d
    1271: 44 89 95 40 ff ff ff         	movl	%r10d, -0xc0(%rbp)
    1278: e9 7b ff ff ff               	jmp	0x11f8 <XXH32_finalize+0xb18>
    127d: e9 b3 05 00 00               	jmp	0x1835 <XXH32_finalize+0x1155>
    1282: bf 00 00 00 00               	movl	$0x0, %edi
    1287: e9 80 00 00 00               	jmp	0x130c <XXH32_finalize+0xc2c>
    128c: 48 89 f7                     	movq	%rsi, %rdi
    128f: 48 89 f9                     	movq	%rdi, %rcx
    1292: 44 89 e2                     	movl	%r12d, %edx
    1295: e8 00 00 00 00               	callq	0x129a <XXH32_finalize+0xbba>
    129a: 41 89 c6                     	movl	%eax, %r14d
    129d: 41 bb 3d ae b2 c2            	movl	$0xc2b2ae3d, %r11d      # imm = 0xC2B2AE3D
    12a3: 44 89 f7                     	movl	%r14d, %edi
    12a6: 41 0f af fb                  	imull	%r11d, %edi
    12aa: 41 89 da                     	movl	%ebx, %r10d
    12ad: 41 01 fa                     	addl	%edi, %r10d
    12b0: 44 89 95 48 ff ff ff         	movl	%r10d, -0xb8(%rbp)
    12b7: bb 04 00 00 00               	movl	$0x4, %ebx
    12bc: 4c 63 f3                     	movslq	%ebx, %r14
    12bf: 4e 8d 3c 36                  	leaq	(%rsi,%r14), %r15
    12c3: bf 11 00 00 00               	movl	$0x11, %edi
    12c8: 89 fb                        	movl	%edi, %ebx
    12ca: 44 8b 95 48 ff ff ff         	movl	-0xb8(%rbp), %r10d
    12d1: 89 d9                        	movl	%ebx, %ecx
    12d3: 45 89 d6                     	movl	%r10d, %r14d
    12d6: 41 d3 e6                     	shll	%cl, %r14d
    12d9: be 0f 00 00 00               	movl	$0xf, %esi
    12de: 89 f7                        	movl	%esi, %edi
    12e0: 44 8b 95 48 ff ff ff         	movl	-0xb8(%rbp), %r10d
    12e7: 89 f9                        	movl	%edi, %ecx
    12e9: 44 89 d6                     	movl	%r10d, %esi
    12ec: d3 ee                        	shrl	%cl, %esi
    12ee: 44 89 f3                     	movl	%r14d, %ebx
    12f1: 09 f3                        	orl	%esi, %ebx
    12f3: 41 be 2f eb d4 27            	movl	$0x27d4eb2f, %r14d      # imm = 0x27D4EB2F
    12f9: 41 89 da                     	movl	%ebx, %r10d
    12fc: 45 0f af d6                  	imull	%r14d, %r10d
    1300: 44 89 95 50 ff ff ff         	movl	%r10d, -0xb0(%rbp)
    1307: e9 76 ff ff ff               	jmp	0x1282 <XXH32_finalize+0xba2>
    130c: e9 49 05 00 00               	jmp	0x185a <XXH32_finalize+0x117a>
    1311: 41 be 00 00 00 00            	movl	$0x0, %r14d
    1317: e9 86 00 00 00               	jmp	0x13a2 <XXH32_finalize+0xcc2>
    131c: 49 89 ff                     	movq	%rdi, %r15
    131f: 4c 89 f9                     	movq	%r15, %rcx
    1322: 44 89 e2                     	movl	%r12d, %edx
    1325: e8 00 00 00 00               	callq	0x132a <XXH32_finalize+0xc4a>
    132a: 41 89 c6                     	movl	%eax, %r14d
    132d: 41 bb 3d ae b2 c2            	movl	$0xc2b2ae3d, %r11d      # imm = 0xC2B2AE3D
    1333: 45 89 f7                     	movl	%r14d, %r15d
    1336: 45 0f af fb                  	imull	%r11d, %r15d
    133a: 41 89 f2                     	movl	%esi, %r10d
    133d: 45 01 fa                     	addl	%r15d, %r10d
    1340: 44 89 95 58 ff ff ff         	movl	%r10d, -0xa8(%rbp)
    1347: 41 be 04 00 00 00            	movl	$0x4, %r14d
    134d: 4d 63 fe                     	movslq	%r14d, %r15
    1350: 4a 8d 1c 3f                  	leaq	(%rdi,%r15), %rbx
    1354: 41 be 11 00 00 00            	movl	$0x11, %r14d
    135a: 45 89 f7                     	movl	%r14d, %r15d
    135d: 44 8b 95 58 ff ff ff         	movl	-0xa8(%rbp), %r10d
    1364: 44 89 f9                     	movl	%r15d, %ecx
    1367: 45 89 d6                     	movl	%r10d, %r14d
    136a: 41 d3 e6                     	shll	%cl, %r14d
    136d: bf 0f 00 00 00               	movl	$0xf, %edi
    1372: 89 fe                        	movl	%edi, %esi
    1374: 44 8b 95 58 ff ff ff         	movl	-0xa8(%rbp), %r10d
    137b: 89 f1                        	movl	%esi, %ecx
    137d: 45 89 d7                     	movl	%r10d, %r15d
    1380: 41 d3 ef                     	shrl	%cl, %r15d
    1383: 44 89 f6                     	movl	%r14d, %esi
    1386: 44 09 fe                     	orl	%r15d, %esi
    1389: 41 bf 2f eb d4 27            	movl	$0x27d4eb2f, %r15d      # imm = 0x27D4EB2F
    138f: 41 89 f2                     	movl	%esi, %r10d
    1392: 45 0f af d7                  	imull	%r15d, %r10d
    1396: 44 89 95 60 ff ff ff         	movl	%r10d, -0xa0(%rbp)
    139d: e9 6f ff ff ff               	jmp	0x1311 <XXH32_finalize+0xc31>
    13a2: e9 d7 04 00 00               	jmp	0x187e <XXH32_finalize+0x119e>
    13a7: bf 00 00 00 00               	movl	$0x0, %edi
    13ac: eb 71                        	jmp	0x141f <XXH32_finalize+0xd3f>
    13ae: be 01 00 00 00               	movl	$0x1, %esi
    13b3: 48 63 de                     	movslq	%esi, %rbx
    13b6: 4d 8d 34 1c                  	leaq	(%r12,%rbx), %r14
    13ba: 41 8a 34 24                  	movb	(%r12), %sil
    13be: 41 bc b1 67 56 16            	movl	$0x165667b1, %r12d      # imm = 0x165667B1
    13c4: 40 0f b6 de                  	movzbl	%sil, %ebx
    13c8: 89 de                        	movl	%ebx, %esi
    13ca: 41 0f af f4                  	imull	%r12d, %esi
    13ce: 89 fb                        	movl	%edi, %ebx
    13d0: 01 f3                        	addl	%esi, %ebx
    13d2: bf 0b 00 00 00               	movl	$0xb, %edi
    13d7: 41 89 fc                     	movl	%edi, %r12d
    13da: 44 89 e1                     	movl	%r12d, %ecx
    13dd: 41 89 da                     	movl	%ebx, %r10d
    13e0: 41 d3 e2                     	shll	%cl, %r10d
    13e3: 44 89 95 68 ff ff ff         	movl	%r10d, -0x98(%rbp)
    13ea: be 15 00 00 00               	movl	$0x15, %esi
    13ef: 89 f7                        	movl	%esi, %edi
    13f1: 89 f9                        	movl	%edi, %ecx
    13f3: 41 89 dc                     	movl	%ebx, %r12d
    13f6: 41 d3 ec                     	shrl	%cl, %r12d
    13f9: 44 8b 95 68 ff ff ff         	movl	-0x98(%rbp), %r10d
    1400: 45 09 e2                     	orl	%r12d, %r10d
    1403: 44 89 95 70 ff ff ff         	movl	%r10d, -0x90(%rbp)
    140a: bb b1 79 37 9e               	movl	$0x9e3779b1, %ebx       # imm = 0x9E3779B1
    140f: 44 8b 95 70 ff ff ff         	movl	-0x90(%rbp), %r10d
    1416: 45 89 d7                     	movl	%r10d, %r15d
    1419: 44 0f af fb                  	imull	%ebx, %r15d
    141d: eb 88                        	jmp	0x13a7 <XXH32_finalize+0xcc7>
    141f: e9 7d 04 00 00               	jmp	0x18a1 <XXH32_finalize+0x11c1>
    1424: be 00 00 00 00               	movl	$0x0, %esi
    1429: eb 5b                        	jmp	0x1486 <XXH32_finalize+0xda6>
    142b: bf 01 00 00 00               	movl	$0x1, %edi
    1430: 4c 63 ff                     	movslq	%edi, %r15
    1433: 4e 8d 14 3e                  	leaq	(%rsi,%r15), %r10
    1437: 4c 89 95 78 ff ff ff         	movq	%r10, -0x88(%rbp)
    143e: 8a 1e                        	movb	(%rsi), %bl
    1440: bf b1 67 56 16               	movl	$0x165667b1, %edi       # imm = 0x165667B1
    1445: 44 0f b6 fb                  	movzbl	%bl, %r15d
    1449: 44 89 fb                     	movl	%r15d, %ebx
    144c: 0f af df                     	imull	%edi, %ebx
    144f: 45 89 e7                     	movl	%r12d, %r15d
    1452: 41 01 df                     	addl	%ebx, %r15d
    1455: be 0b 00 00 00               	movl	$0xb, %esi
    145a: 89 f7                        	movl	%esi, %edi
    145c: 89 f9                        	movl	%edi, %ecx
    145e: 45 89 fc                     	movl	%r15d, %r12d
    1461: 41 d3 e4                     	shll	%cl, %r12d
    1464: bb 15 00 00 00               	movl	$0x15, %ebx
    1469: 89 de                        	movl	%ebx, %esi
    146b: 89 f1                        	movl	%esi, %ecx
    146d: 44 89 ff                     	movl	%r15d, %edi
    1470: d3 ef                        	shrl	%cl, %edi
    1472: 45 89 e7                     	movl	%r12d, %r15d
    1475: 41 09 ff                     	orl	%edi, %r15d
    1478: bb b1 79 37 9e               	movl	$0x9e3779b1, %ebx       # imm = 0x9E3779B1
    147d: 45 89 fe                     	movl	%r15d, %r14d
    1480: 44 0f af f3                  	imull	%ebx, %r14d
    1484: eb 9e                        	jmp	0x1424 <XXH32_finalize+0xd44>
    1486: e9 38 04 00 00               	jmp	0x18c3 <XXH32_finalize+0x11e3>
    148b: bb 00 00 00 00               	movl	$0x0, %ebx
    1490: eb 68                        	jmp	0x14fa <XXH32_finalize+0xe1a>
    1492: be 01 00 00 00               	movl	$0x1, %esi
    1497: 48 63 fe                     	movslq	%esi, %rdi
    149a: 4d 8d 24 3e                  	leaq	(%r14,%rdi), %r12
    149e: 45 8a 3e                     	movb	(%r14), %r15b
    14a1: be b1 67 56 16               	movl	$0x165667b1, %esi       # imm = 0x165667B1
    14a6: 41 0f b6 ff                  	movzbl	%r15b, %edi
    14aa: 41 89 fe                     	movl	%edi, %r14d
    14ad: 44 0f af f6                  	imull	%esi, %r14d
    14b1: 41 89 da                     	movl	%ebx, %r10d
    14b4: 45 01 f2                     	addl	%r14d, %r10d
    14b7: 44 89 55 80                  	movl	%r10d, -0x80(%rbp)
    14bb: bb 0b 00 00 00               	movl	$0xb, %ebx
    14c0: 89 de                        	movl	%ebx, %esi
    14c2: 44 8b 55 80                  	movl	-0x80(%rbp), %r10d
    14c6: 89 f1                        	movl	%esi, %ecx
    14c8: 44 89 d7                     	movl	%r10d, %edi
    14cb: d3 e7                        	shll	%cl, %edi
    14cd: 41 bf 15 00 00 00            	movl	$0x15, %r15d
    14d3: 44 89 fb                     	movl	%r15d, %ebx
    14d6: 44 8b 55 80                  	movl	-0x80(%rbp), %r10d
    14da: 89 d9                        	movl	%ebx, %ecx
    14dc: 44 89 d6                     	movl	%r10d, %esi
    14df: d3 ee                        	shrl	%cl, %esi
    14e1: 41 89 ff                     	movl	%edi, %r15d
    14e4: 41 09 f7                     	orl	%esi, %r15d
    14e7: 41 be b1 79 37 9e            	movl	$0x9e3779b1, %r14d      # imm = 0x9E3779B1
    14ed: 45 89 fa                     	movl	%r15d, %r10d
    14f0: 45 0f af d6                  	imull	%r14d, %r10d
    14f4: 44 89 55 88                  	movl	%r10d, -0x78(%rbp)
    14f8: eb 91                        	jmp	0x148b <XXH32_finalize+0xdab>
    14fa: e9 e5 03 00 00               	jmp	0x18e4 <XXH32_finalize+0x1204>
    14ff: eb 02                        	jmp	0x1503 <XXH32_finalize+0xe23>
    1501: eb 00                        	jmp	0x1503 <XXH32_finalize+0xe23>
    1503: 44 89 e8                     	movl	%r13d, %eax
    1506: 48 81 c4 d8 01 00 00         	addq	$0x1d8, %rsp            # imm = 0x1D8
    150d: 41 5f                        	popq	%r15
    150f: 41 5e                        	popq	%r14
    1511: 41 5d                        	popq	%r13
    1513: 41 5c                        	popq	%r12
    1515: 5f                           	popq	%rdi
    1516: 5e                           	popq	%rsi
    1517: 5b                           	popq	%rbx
    1518: 5d                           	popq	%rbp
    1519: c3                           	retq
    151a: 4c 89 bd 10 fe ff ff         	movq	%r15, -0x1f0(%rbp)
    1521: 48 89 bd 18 fe ff ff         	movq	%rdi, -0x1e8(%rbp)
    1528: 44 89 ef                     	movl	%r13d, %edi
    152b: e9 43 f2 ff ff               	jmp	0x773 <XXH32_finalize+0x93>
    1530: 89 fe                        	movl	%edi, %esi
    1532: 4c 8b 95 18 fe ff ff         	movq	-0x1e8(%rbp), %r10
    1539: 4c 89 95 20 fe ff ff         	movq	%r10, -0x1e0(%rbp)
    1540: 48 8b bd 10 fe ff ff         	movq	-0x1f0(%rbp), %rdi
    1547: e9 4f f2 ff ff               	jmp	0x79b <XXH32_finalize+0xbb>
    154c: 8b b5 68 fe ff ff            	movl	-0x198(%rbp), %esi
    1552: 48 8b bd 60 fe ff ff         	movq	-0x1a0(%rbp), %rdi
    1559: e9 3d f2 ff ff               	jmp	0x79b <XXH32_finalize+0xbb>
    155e: 8b bd 68 fe ff ff            	movl	-0x198(%rbp), %edi
    1564: 4c 8b 95 60 fe ff ff         	movq	-0x1a0(%rbp), %r10
    156b: 4c 89 95 10 fe ff ff         	movq	%r10, -0x1f0(%rbp)
    1572: 48 89 b5 18 fe ff ff         	movq	%rsi, -0x1e8(%rbp)
    1579: e9 f5 f1 ff ff               	jmp	0x773 <XXH32_finalize+0x93>
    157e: 89 bd 28 fe ff ff            	movl	%edi, -0x1d8(%rbp)
    1584: 4c 8b b5 10 fe ff ff         	movq	-0x1f0(%rbp), %r14
    158b: 48 8b b5 18 fe ff ff         	movq	-0x1e8(%rbp), %rsi
    1592: e9 88 f2 ff ff               	jmp	0x81f <XXH32_finalize+0x13f>
    1597: 44 8b 95 28 fe ff ff         	movl	-0x1d8(%rbp), %r10d
    159e: 44 89 95 30 fe ff ff         	movl	%r10d, -0x1d0(%rbp)
    15a5: 4c 89 b5 38 fe ff ff         	movq	%r14, -0x1c8(%rbp)
    15ac: 49 89 f6                     	movq	%rsi, %r14
    15af: e9 08 f3 ff ff               	jmp	0x8bc <XXH32_finalize+0x1dc>
    15b4: 89 b5 30 fe ff ff            	movl	%esi, -0x1d0(%rbp)
    15ba: 4c 8b 95 70 fe ff ff         	movq	-0x190(%rbp), %r10
    15c1: 4c 89 95 38 fe ff ff         	movq	%r10, -0x1c8(%rbp)
    15c8: e9 ef f2 ff ff               	jmp	0x8bc <XXH32_finalize+0x1dc>
    15cd: 89 b5 28 fe ff ff            	movl	%esi, -0x1d8(%rbp)
    15d3: 4c 8b b5 70 fe ff ff         	movq	-0x190(%rbp), %r14
    15da: 48 8b b5 80 fe ff ff         	movq	-0x180(%rbp), %rsi
    15e1: e9 39 f2 ff ff               	jmp	0x81f <XXH32_finalize+0x13f>
    15e6: 44 89 ef                     	movl	%r13d, %edi
    15e9: 4d 89 fe                     	movq	%r15, %r14
    15ec: e9 87 f3 ff ff               	jmp	0x978 <XXH32_finalize+0x298>
    15f1: 44 89 ef                     	movl	%r13d, %edi
    15f4: 4c 89 fe                     	movq	%r15, %rsi
    15f7: e9 81 f3 ff ff               	jmp	0x97d <XXH32_finalize+0x29d>
    15fc: 44 89 ee                     	movl	%r13d, %esi
    15ff: 4d 89 fe                     	movq	%r15, %r14
    1602: e9 80 f3 ff ff               	jmp	0x987 <XXH32_finalize+0x2a7>
    1607: 44 89 ee                     	movl	%r13d, %esi
    160a: 4c 89 ff                     	movq	%r15, %rdi
    160d: e9 7a f3 ff ff               	jmp	0x98c <XXH32_finalize+0x2ac>
    1612: 44 89 ee                     	movl	%r13d, %esi
    1615: 4d 89 fe                     	movq	%r15, %r14
    1618: e9 79 f3 ff ff               	jmp	0x996 <XXH32_finalize+0x2b6>
    161d: 44 89 ef                     	movl	%r13d, %edi
    1620: 4d 89 fe                     	movq	%r15, %r14
    1623: e9 73 f3 ff ff               	jmp	0x99b <XXH32_finalize+0x2bb>
    1628: 45 89 ee                     	movl	%r13d, %r14d
    162b: 4c 89 fe                     	movq	%r15, %rsi
    162e: e9 72 f3 ff ff               	jmp	0x9a5 <XXH32_finalize+0x2c5>
    1633: 44 89 ee                     	movl	%r13d, %esi
    1636: 4d 89 fe                     	movq	%r15, %r14
    1639: e9 6c f3 ff ff               	jmp	0x9aa <XXH32_finalize+0x2ca>
    163e: 44 89 ee                     	movl	%r13d, %esi
    1641: 4c 89 ff                     	movq	%r15, %rdi
    1644: e9 66 f3 ff ff               	jmp	0x9af <XXH32_finalize+0x2cf>
    1649: 44 89 ef                     	movl	%r13d, %edi
    164c: 4c 89 fe                     	movq	%r15, %rsi
    164f: e9 60 f3 ff ff               	jmp	0x9b4 <XXH32_finalize+0x2d4>
    1654: 44 89 ee                     	movl	%r13d, %esi
    1657: 4d 89 fe                     	movq	%r15, %r14
    165a: e9 5a f3 ff ff               	jmp	0x9b9 <XXH32_finalize+0x2d9>
    165f: 44 89 ef                     	movl	%r13d, %edi
    1662: e9 57 f3 ff ff               	jmp	0x9be <XXH32_finalize+0x2de>
    1667: 44 89 ee                     	movl	%r13d, %esi
    166a: 4c 89 ff                     	movq	%r15, %rdi
    166d: e9 7a f4 ff ff               	jmp	0xaec <XXH32_finalize+0x40c>
    1672: 8b b5 90 fe ff ff            	movl	-0x170(%rbp), %esi
    1678: 48 8b bd 88 fe ff ff         	movq	-0x178(%rbp), %rdi
    167f: e9 68 f4 ff ff               	jmp	0xaec <XXH32_finalize+0x40c>
    1684: 8b bd 90 fe ff ff            	movl	-0x170(%rbp), %edi
    168a: 4c 8b b5 88 fe ff ff         	movq	-0x178(%rbp), %r14
    1691: e9 e2 f2 ff ff               	jmp	0x978 <XXH32_finalize+0x298>
    1696: 4c 89 f6                     	movq	%r14, %rsi
    1699: e9 c0 f4 ff ff               	jmp	0xb5e <XXH32_finalize+0x47e>
    169e: 8b bd a0 fe ff ff            	movl	-0x160(%rbp), %edi
    16a4: 4c 89 f6                     	movq	%r14, %rsi
    16a7: e9 b2 f4 ff ff               	jmp	0xb5e <XXH32_finalize+0x47e>
    16ac: 8b bd a0 fe ff ff            	movl	-0x160(%rbp), %edi
    16b2: 4c 89 f6                     	movq	%r14, %rsi
    16b5: e9 c3 f2 ff ff               	jmp	0x97d <XXH32_finalize+0x29d>
    16ba: 41 89 fe                     	movl	%edi, %r14d
    16bd: 48 89 f7                     	movq	%rsi, %rdi
    16c0: e9 14 f5 ff ff               	jmp	0xbd9 <XXH32_finalize+0x4f9>
    16c5: 44 8b b5 b0 fe ff ff         	movl	-0x150(%rbp), %r14d
    16cc: 4c 89 ff                     	movq	%r15, %rdi
    16cf: e9 05 f5 ff ff               	jmp	0xbd9 <XXH32_finalize+0x4f9>
    16d4: 44 89 ee                     	movl	%r13d, %esi
    16d7: 4d 89 fe                     	movq	%r15, %r14
    16da: e9 de f5 ff ff               	jmp	0xcbd <XXH32_finalize+0x5dd>
    16df: 8b b5 c0 fe ff ff            	movl	-0x140(%rbp), %esi
    16e5: 4c 8b b5 b8 fe ff ff         	movq	-0x148(%rbp), %r14
    16ec: e9 cc f5 ff ff               	jmp	0xcbd <XXH32_finalize+0x5dd>
    16f1: 8b b5 c0 fe ff ff            	movl	-0x140(%rbp), %esi
    16f7: 4c 8b b5 b8 fe ff ff         	movq	-0x148(%rbp), %r14
    16fe: e9 84 f2 ff ff               	jmp	0x987 <XXH32_finalize+0x2a7>
    1703: 4d 89 f7                     	movq	%r14, %r15
    1706: e9 25 f6 ff ff               	jmp	0xd30 <XXH32_finalize+0x650>
    170b: 8b b5 c8 fe ff ff            	movl	-0x138(%rbp), %esi
    1711: 4d 89 f7                     	movq	%r14, %r15
    1714: e9 17 f6 ff ff               	jmp	0xd30 <XXH32_finalize+0x650>
    1719: 8b b5 c8 fe ff ff            	movl	-0x138(%rbp), %esi
    171f: 4c 89 f7                     	movq	%r14, %rdi
    1722: e9 65 f2 ff ff               	jmp	0x98c <XXH32_finalize+0x2ac>
    1727: 89 b5 40 fe ff ff            	movl	%esi, -0x1c0(%rbp)
    172d: 48 89 fb                     	movq	%rdi, %rbx
    1730: e9 66 f6 ff ff               	jmp	0xd9b <XXH32_finalize+0x6bb>
    1735: 44 8b 95 d0 fe ff ff         	movl	-0x130(%rbp), %r10d
    173c: 44 89 95 40 fe ff ff         	movl	%r10d, -0x1c0(%rbp)
    1743: 4c 89 fb                     	movq	%r15, %rbx
    1746: e9 50 f6 ff ff               	jmp	0xd9b <XXH32_finalize+0x6bb>
    174b: 8b 9d d0 fe ff ff            	movl	-0x130(%rbp), %ebx
    1751: 4c 89 fe                     	movq	%r15, %rsi
    1754: e9 b6 f6 ff ff               	jmp	0xe0f <XXH32_finalize+0x72f>
    1759: 8b 9d e0 fe ff ff            	movl	-0x120(%rbp), %ebx
    175f: 4c 89 f6                     	movq	%r14, %rsi
    1762: e9 a8 f6 ff ff               	jmp	0xe0f <XXH32_finalize+0x72f>
    1767: 44 89 ee                     	movl	%r13d, %esi
    176a: 4c 89 bd 48 fe ff ff         	movq	%r15, -0x1b8(%rbp)
    1771: e9 7a f7 ff ff               	jmp	0xef0 <XXH32_finalize+0x810>
    1776: 8b b5 f0 fe ff ff            	movl	-0x110(%rbp), %esi
    177c: 48 89 bd 48 fe ff ff         	movq	%rdi, -0x1b8(%rbp)
    1783: e9 68 f7 ff ff               	jmp	0xef0 <XXH32_finalize+0x810>
    1788: 8b b5 f0 fe ff ff            	movl	-0x110(%rbp), %esi
    178e: 49 89 fe                     	movq	%rdi, %r14
    1791: e9 00 f2 ff ff               	jmp	0x996 <XXH32_finalize+0x2b6>
    1796: 89 f7                        	movl	%esi, %edi
    1798: 4c 89 f3                     	movq	%r14, %rbx
    179b: e9 f0 f7 ff ff               	jmp	0xf90 <XXH32_finalize+0x8b0>
    17a0: 8b bd 00 ff ff ff            	movl	-0x100(%rbp), %edi
    17a6: 48 8b 9d f8 fe ff ff         	movq	-0x108(%rbp), %rbx
    17ad: e9 de f7 ff ff               	jmp	0xf90 <XXH32_finalize+0x8b0>
    17b2: 8b bd 00 ff ff ff            	movl	-0x100(%rbp), %edi
    17b8: 4c 8b b5 f8 fe ff ff         	movq	-0x108(%rbp), %r14
    17bf: e9 d7 f1 ff ff               	jmp	0x99b <XXH32_finalize+0x2bb>
    17c4: 89 fb                        	movl	%edi, %ebx
    17c6: 4c 89 f6                     	movq	%r14, %rsi
    17c9: e9 3f f8 ff ff               	jmp	0x100d <XXH32_finalize+0x92d>
    17ce: 8b 9d 10 ff ff ff            	movl	-0xf0(%rbp), %ebx
    17d4: 48 8b b5 08 ff ff ff         	movq	-0xf8(%rbp), %rsi
    17db: e9 2d f8 ff ff               	jmp	0x100d <XXH32_finalize+0x92d>
    17e0: 44 8b 95 10 ff ff ff         	movl	-0xf0(%rbp), %r10d
    17e7: 44 89 95 50 fe ff ff         	movl	%r10d, -0x1b0(%rbp)
    17ee: 4c 8b b5 08 ff ff ff         	movq	-0xf8(%rbp), %r14
    17f5: e9 91 f8 ff ff               	jmp	0x108b <XXH32_finalize+0x9ab>
    17fa: 89 bd 50 fe ff ff            	movl	%edi, -0x1b0(%rbp)
    1800: 49 89 f6                     	movq	%rsi, %r14
    1803: e9 83 f8 ff ff               	jmp	0x108b <XXH32_finalize+0x9ab>
    1808: 41 89 fe                     	movl	%edi, %r14d
    180b: e9 1f f9 ff ff               	jmp	0x112f <XXH32_finalize+0xa4f>
    1810: 41 89 de                     	movl	%ebx, %r14d
    1813: 4c 89 fe                     	movq	%r15, %rsi
    1816: e9 14 f9 ff ff               	jmp	0x112f <XXH32_finalize+0xa4f>
    181b: 4c 89 fb                     	movq	%r15, %rbx
    181e: 45 89 ef                     	movl	%r13d, %r15d
    1821: e9 d9 f9 ff ff               	jmp	0x11ff <XXH32_finalize+0xb1f>
    1826: 44 8b bd 40 ff ff ff         	movl	-0xc0(%rbp), %r15d
    182d: 4c 89 f3                     	movq	%r14, %rbx
    1830: e9 ca f9 ff ff               	jmp	0x11ff <XXH32_finalize+0xb1f>
    1835: 4c 89 f6                     	movq	%r14, %rsi
    1838: 44 8b b5 40 ff ff ff         	movl	-0xc0(%rbp), %r14d
    183f: e9 61 f1 ff ff               	jmp	0x9a5 <XXH32_finalize+0x2c5>
    1844: 44 89 f3                     	movl	%r14d, %ebx
    1847: e9 40 fa ff ff               	jmp	0x128c <XXH32_finalize+0xbac>
    184c: 8b 9d 50 ff ff ff            	movl	-0xb0(%rbp), %ebx
    1852: 4c 89 fe                     	movq	%r15, %rsi
    1855: e9 32 fa ff ff               	jmp	0x128c <XXH32_finalize+0xbac>
    185a: 8b b5 50 ff ff ff            	movl	-0xb0(%rbp), %esi
    1860: 4d 89 fe                     	movq	%r15, %r14
    1863: e9 42 f1 ff ff               	jmp	0x9aa <XXH32_finalize+0x2ca>
    1868: 4c 89 f7                     	movq	%r14, %rdi
    186b: e9 ac fa ff ff               	jmp	0x131c <XXH32_finalize+0xc3c>
    1870: 8b b5 60 ff ff ff            	movl	-0xa0(%rbp), %esi
    1876: 48 89 df                     	movq	%rbx, %rdi
    1879: e9 9e fa ff ff               	jmp	0x131c <XXH32_finalize+0xc3c>
    187e: 8b b5 60 ff ff ff            	movl	-0xa0(%rbp), %esi
    1884: 48 89 df                     	movq	%rbx, %rdi
    1887: e9 23 f1 ff ff               	jmp	0x9af <XXH32_finalize+0x2cf>
    188c: 49 89 fc                     	movq	%rdi, %r12
    188f: 89 f7                        	movl	%esi, %edi
    1891: e9 18 fb ff ff               	jmp	0x13ae <XXH32_finalize+0xcce>
    1896: 44 89 ff                     	movl	%r15d, %edi
    1899: 4d 89 f4                     	movq	%r14, %r12
    189c: e9 0d fb ff ff               	jmp	0x13ae <XXH32_finalize+0xcce>
    18a1: 44 89 ff                     	movl	%r15d, %edi
    18a4: 4c 89 f6                     	movq	%r14, %rsi
    18a7: e9 08 f1 ff ff               	jmp	0x9b4 <XXH32_finalize+0x2d4>
    18ac: 41 89 fc                     	movl	%edi, %r12d
    18af: e9 77 fb ff ff               	jmp	0x142b <XXH32_finalize+0xd4b>
    18b4: 45 89 f4                     	movl	%r14d, %r12d
    18b7: 48 8b b5 78 ff ff ff         	movq	-0x88(%rbp), %rsi
    18be: e9 68 fb ff ff               	jmp	0x142b <XXH32_finalize+0xd4b>
    18c3: 44 89 f6                     	movl	%r14d, %esi
    18c6: 4c 8b b5 78 ff ff ff         	movq	-0x88(%rbp), %r14
    18cd: e9 e7 f0 ff ff               	jmp	0x9b9 <XXH32_finalize+0x2d9>
    18d2: 89 f3                        	movl	%esi, %ebx
    18d4: e9 b9 fb ff ff               	jmp	0x1492 <XXH32_finalize+0xdb2>
    18d9: 8b 5d 88                     	movl	-0x78(%rbp), %ebx
    18dc: 4d 89 e6                     	movq	%r12, %r14
    18df: e9 ae fb ff ff               	jmp	0x1492 <XXH32_finalize+0xdb2>
    18e4: 8b 7d 88                     	movl	-0x78(%rbp), %edi
    18e7: e9 d2 f0 ff ff               	jmp	0x9be <XXH32_finalize+0x2de>
    18ec: 90                           	nop
    18ed: 90                           	nop
    18ee: 90                           	nop
    18ef: 90                           	nop
