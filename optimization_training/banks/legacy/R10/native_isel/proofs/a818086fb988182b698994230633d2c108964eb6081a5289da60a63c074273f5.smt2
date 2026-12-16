(set-logic QF_BV)
(declare-fun x () (_ BitVec 32))
(assert (not (and (bvult (_ bv13 32) (_ bv32 32)) (bvult (_ bv19 32) (_ bv32 32)))))
(check-sat)
