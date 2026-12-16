(set-logic QF_BV)
(assert (not (and true (= (bvmul (bvmul (_ bv0 32) (_ bv100 32)) (_ bv100 32)) (_ bv0 32)))))
(check-sat)
