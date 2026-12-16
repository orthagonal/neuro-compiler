(set-logic QF_BV)
(declare-fun x () (_ BitVec 32))
(assert (not (and (bvult (_ bv17 32) (_ bv32 32)) (bvult (_ bv15 32) (_ bv32 32)))))
(check-sat)
