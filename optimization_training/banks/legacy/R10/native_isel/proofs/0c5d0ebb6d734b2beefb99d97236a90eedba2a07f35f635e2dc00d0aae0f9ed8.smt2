(set-logic QF_BV)
(declare-fun x () (_ BitVec 32))
(assert (not (and (bvult (_ bv11 32) (_ bv32 32)) (bvult (_ bv21 32) (_ bv32 32)))))
(check-sat)
