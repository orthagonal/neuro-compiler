
optimization_training/runs/xxhash_code_size_compare/baseline.obj:	file format coff-x86-64

Disassembly of section .text:

0000000000000660 <XXH32_finalize>:
     660: 55                           	pushq	%rbp
     661: 48 89 e5                     	movq	%rsp, %rbp
     664: 53                           	pushq	%rbx
     665: 56                           	pushq	%rsi
     666: 57                           	pushq	%rdi
     667: 41 54                        	pushq	%r12
     669: 41 55                        	pushq	%r13
     66b: 41 56                        	pushq	%r14
     66d: 41 57                        	pushq	%r15
     66f: 48 83 ec 58                  	subq	$0x58, %rsp
     673: 41 89 cd                     	movl	%ecx, %r13d
     676: 49 89 d7                     	movq	%rdx, %r15
     679: 4c 89 c6                     	movq	%r8, %rsi
     67c: 45 89 cc                     	movl	%r9d, %r12d
     67f: 49 83 ff 00                  	cmpq	$0x0, %r15
     683: 74 02                        	je	0x687 <XXH32_finalize+0x27>
     685: eb 24                        	jmp	0x6ab <XXH32_finalize+0x4b>
     687: 41 be 00 00 00 00            	movl	$0x0, %r14d
     68d: 49 63 de                     	movslq	%r14d, %rbx
     690: 41 be 00 00 00 00            	movl	$0x0, %r14d
     696: bf 01 00 00 00               	movl	$0x1, %edi
     69b: 48 39 de                     	cmpq	%rbx, %rsi
     69e: 44 89 f3                     	movl	%r14d, %ebx
     6a1: 0f 44 df                     	cmovel	%edi, %ebx
     6a4: 83 fb 00                     	cmpl	$0x0, %ebx
     6a7: 74 1f                        	je	0x6c8 <XXH32_finalize+0x68>
     6a9: eb 1f                        	jmp	0x6ca <XXH32_finalize+0x6a>
     6ab: eb 00                        	jmp	0x6ad <XXH32_finalize+0x4d>
     6ad: bb 00 00 00 00               	movl	$0x0, %ebx
     6b2: bf 00 00 00 00               	movl	$0x0, %edi
     6b7: 41 be 01 00 00 00            	movl	$0x1, %r14d
     6bd: 83 fb 00                     	cmpl	$0x0, %ebx
     6c0: 89 fb                        	movl	%edi, %ebx
     6c2: 41 0f 44 de                  	cmovel	%r14d, %ebx
     6c6: eb 06                        	jmp	0x6ce <XXH32_finalize+0x6e>
     6c8: eb 02                        	jmp	0x6cc <XXH32_finalize+0x6c>
     6ca: eb 00                        	jmp	0x6cc <XXH32_finalize+0x6c>
     6cc: eb df                        	jmp	0x6ad <XXH32_finalize+0x4d>
     6ce: bf 0f 00 00 00               	movl	$0xf, %edi
     6d3: 48 63 df                     	movslq	%edi, %rbx
     6d6: 48 89 f7                     	movq	%rsi, %rdi
     6d9: 48 21 df                     	andq	%rbx, %rdi
     6dc: e9 83 01 00 00               	jmp	0x864 <XXH32_finalize+0x204>
     6e1: 41 be 04 00 00 00            	movl	$0x4, %r14d
     6e7: 4d 63 fe                     	movslq	%r14d, %r15
     6ea: 4d 39 fd                     	cmpq	%r15, %r13
     6ed: 73 02                        	jae	0x6f1 <XXH32_finalize+0x91>
     6ef: eb 05                        	jmp	0x6f6 <XXH32_finalize+0x96>
     6f1: e9 85 01 00 00               	jmp	0x87b <XXH32_finalize+0x21b>
     6f6: e9 9c 01 00 00               	jmp	0x897 <XXH32_finalize+0x237>
     6fb: bb 00 00 00 00               	movl	$0x0, %ebx
     700: eb 5d                        	jmp	0x75f <XXH32_finalize+0xff>
     702: 49 89 ff                     	movq	%rdi, %r15
     705: 4c 89 f9                     	movq	%r15, %rcx
     708: 44 89 e2                     	movl	%r12d, %edx
     70b: e8 00 00 00 00               	callq	0x710 <XXH32_finalize+0xb0>
     710: 89 c3                        	movl	%eax, %ebx
     712: 41 bf 3d ae b2 c2            	movl	$0xc2b2ae3d, %r15d      # imm = 0xC2B2AE3D
     718: 41 0f af df                  	imull	%r15d, %ebx
     71c: 41 89 f7                     	movl	%esi, %r15d
     71f: 41 01 df                     	addl	%ebx, %r15d
     722: 41 be 04 00 00 00            	movl	$0x4, %r14d
     728: 49 63 de                     	movslq	%r14d, %rbx
     72b: 4c 8d 2c 1f                  	leaq	(%rdi,%rbx), %r13
     72f: bb 11 00 00 00               	movl	$0x11, %ebx
     734: 89 de                        	movl	%ebx, %esi
     736: 89 f1                        	movl	%esi, %ecx
     738: 44 89 ff                     	movl	%r15d, %edi
     73b: d3 e7                        	shll	%cl, %edi
     73d: be 0f 00 00 00               	movl	$0xf, %esi
     742: 89 f3                        	movl	%esi, %ebx
     744: 89 d9                        	movl	%ebx, %ecx
     746: 41 d3 ef                     	shrl	%cl, %r15d
     749: 44 09 ff                     	orl	%r15d, %edi
     74c: 41 bf 2f eb d4 27            	movl	$0x27d4eb2f, %r15d      # imm = 0x27D4EB2F
     752: 41 89 fa                     	movl	%edi, %r10d
     755: 45 0f af d7                  	imull	%r15d, %r10d
     759: 44 89 55 98                  	movl	%r10d, -0x68(%rbp)
     75d: eb 9c                        	jmp	0x6fb <XXH32_finalize+0x9b>
     75f: 41 bf 04 00 00 00            	movl	$0x4, %r15d
     765: 4d 63 f7                     	movslq	%r15d, %r14
     768: 4c 8b 55 90                  	movq	-0x70(%rbp), %r10
     76c: 4d 89 d7                     	movq	%r10, %r15
     76f: 4d 29 f7                     	subq	%r14, %r15
     772: e9 12 01 00 00               	jmp	0x889 <XXH32_finalize+0x229>
     777: be 00 00 00 00               	movl	$0x0, %esi
     77c: 48 63 de                     	movslq	%esi, %rbx
     77f: 49 39 df                     	cmpq	%rbx, %r15
     782: 77 02                        	ja	0x786 <XXH32_finalize+0x126>
     784: eb 05                        	jmp	0x78b <XXH32_finalize+0x12b>
     786: e9 1a 01 00 00               	jmp	0x8a5 <XXH32_finalize+0x245>
     78b: 41 bc 0f 00 00 00            	movl	$0xf, %r12d
     791: 45 89 e7                     	movl	%r12d, %r15d
     794: 44 89 f9                     	movl	%r15d, %ecx
     797: 45 89 ee                     	movl	%r13d, %r14d
     79a: 41 d3 ee                     	shrl	%cl, %r14d
     79d: 45 31 f5                     	xorl	%r14d, %r13d
     7a0: bb 77 ca eb 85               	movl	$0x85ebca77, %ebx       # imm = 0x85EBCA77
     7a5: 44 89 ee                     	movl	%r13d, %esi
     7a8: 0f af f3                     	imull	%ebx, %esi
     7ab: bf 0d 00 00 00               	movl	$0xd, %edi
     7b0: 41 89 fc                     	movl	%edi, %r12d
     7b3: 44 89 e1                     	movl	%r12d, %ecx
     7b6: 41 89 f5                     	movl	%esi, %r13d
     7b9: 41 d3 ed                     	shrl	%cl, %r13d
     7bc: 41 89 f6                     	movl	%esi, %r14d
     7bf: 45 31 ee                     	xorl	%r13d, %r14d
     7c2: 41 bf 3d ae b2 c2            	movl	$0xc2b2ae3d, %r15d      # imm = 0xC2B2AE3D
     7c8: 45 0f af f7                  	imull	%r15d, %r14d
     7cc: be 10 00 00 00               	movl	$0x10, %esi
     7d1: 89 f7                        	movl	%esi, %edi
     7d3: 89 f9                        	movl	%edi, %ecx
     7d5: 45 89 f4                     	movl	%r14d, %r12d
     7d8: 41 d3 ec                     	shrl	%cl, %r12d
     7db: 45 31 e6                     	xorl	%r12d, %r14d
     7de: 44 89 f0                     	movl	%r14d, %eax
     7e1: 48 83 c4 58                  	addq	$0x58, %rsp
     7e5: 41 5f                        	popq	%r15
     7e7: 41 5e                        	popq	%r14
     7e9: 41 5d                        	popq	%r13
     7eb: 41 5c                        	popq	%r12
     7ed: 5f                           	popq	%rdi
     7ee: 5e                           	popq	%rsi
     7ef: 5b                           	popq	%rbx
     7f0: 5d                           	popq	%rbp
     7f1: c3                           	retq
     7f2: 41 bd 00 00 00 00            	movl	$0x0, %r13d
     7f8: eb 59                        	jmp	0x853 <XXH32_finalize+0x1f3>
     7fa: bf 01 00 00 00               	movl	$0x1, %edi
     7ff: 4c 63 ff                     	movslq	%edi, %r15
     802: 4b 8d 5c 3d 00               	leaq	(%r13,%r15), %rbx
     807: 41 8a 7d 00                  	movb	(%r13), %dil
     80b: 44 0f b6 ff                  	movzbl	%dil, %r15d
     80f: 45 69 ef b1 67 56 16         	imull	$0x165667b1, %r15d, %r13d # imm = 0x165667B1
     816: 44 89 e7                     	movl	%r12d, %edi
     819: 44 01 ef                     	addl	%r13d, %edi
     81c: 41 bd 0b 00 00 00            	movl	$0xb, %r13d
     822: 45 89 ec                     	movl	%r13d, %r12d
     825: 44 89 e1                     	movl	%r12d, %ecx
     828: 41 89 ff                     	movl	%edi, %r15d
     82b: 41 d3 e7                     	shll	%cl, %r15d
     82e: 41 bc 15 00 00 00            	movl	$0x15, %r12d
     834: 45 89 e5                     	movl	%r12d, %r13d
     837: 44 89 e9                     	movl	%r13d, %ecx
     83a: 41 89 f8                     	movl	%edi, %r8d
     83d: 41 d3 e8                     	shrl	%cl, %r8d
     840: 45 89 fc                     	movl	%r15d, %r12d
     843: 45 09 c4                     	orl	%r8d, %r12d
     846: bf b1 79 37 9e               	movl	$0x9e3779b1, %edi       # imm = 0x9E3779B1
     84b: 44 89 e6                     	movl	%r12d, %esi
     84e: 0f af f7                     	imull	%edi, %esi
     851: eb 9f                        	jmp	0x7f2 <XXH32_finalize+0x192>
     853: 41 bc 01 00 00 00            	movl	$0x1, %r12d
     859: 49 63 fc                     	movslq	%r12d, %rdi
     85c: 4d 89 f4                     	movq	%r14, %r12
     85f: 49 29 fc                     	subq	%rdi, %r12
     862: eb 4f                        	jmp	0x8b3 <XXH32_finalize+0x253>
     864: 44 89 6d a0                  	movl	%r13d, -0x60(%rbp)
     868: 48 89 7d b0                  	movq	%rdi, -0x50(%rbp)
     86c: 44 89 ef                     	movl	%r13d, %edi
     86f: 4c 89 fb                     	movq	%r15, %rbx
     872: 4c 8b 6d b0                  	movq	-0x50(%rbp), %r13
     876: e9 66 fe ff ff               	jmp	0x6e1 <XXH32_finalize+0x81>
     87b: 89 fe                        	movl	%edi, %esi
     87d: 4c 89 6d 90                  	movq	%r13, -0x70(%rbp)
     881: 48 89 df                     	movq	%rbx, %rdi
     884: e9 79 fe ff ff               	jmp	0x702 <XXH32_finalize+0xa2>
     889: 8b 7d 98                     	movl	-0x68(%rbp), %edi
     88c: 4c 89 eb                     	movq	%r13, %rbx
     88f: 4d 89 fd                     	movq	%r15, %r13
     892: e9 4a fe ff ff               	jmp	0x6e1 <XXH32_finalize+0x81>
     897: 49 89 de                     	movq	%rbx, %r14
     89a: 4d 89 ef                     	movq	%r13, %r15
     89d: 41 89 fd                     	movl	%edi, %r13d
     8a0: e9 d2 fe ff ff               	jmp	0x777 <XXH32_finalize+0x117>
     8a5: 45 89 ec                     	movl	%r13d, %r12d
     8a8: 4d 89 f5                     	movq	%r14, %r13
     8ab: 4d 89 fe                     	movq	%r15, %r14
     8ae: e9 47 ff ff ff               	jmp	0x7fa <XXH32_finalize+0x19a>
     8b3: 41 89 f5                     	movl	%esi, %r13d
     8b6: 49 89 de                     	movq	%rbx, %r14
     8b9: 4d 89 e7                     	movq	%r12, %r15
     8bc: e9 b6 fe ff ff               	jmp	0x777 <XXH32_finalize+0x117>
     8c1: 90                           	nop
     8c2: 90                           	nop
     8c3: 90                           	nop
     8c4: 90                           	nop
     8c5: 90                           	nop
     8c6: 90                           	nop
     8c7: 90                           	nop
     8c8: 90                           	nop
     8c9: 90                           	nop
     8ca: 90                           	nop
     8cb: 90                           	nop
     8cc: 90                           	nop
     8cd: 90                           	nop
     8ce: 90                           	nop
     8cf: 90                           	nop
