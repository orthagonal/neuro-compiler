(set-logic QF_BV)
(assert (not (and true (= (bvadd (bvadd (bvmul (bvmul (_ bv0 32) (_ bv100 32)) (_ bv100 32)) (bvmul (_ bv8 32) (_ bv100 32))) (_ bv3 32)) (_ bv803 32)))))
(check-sat)
