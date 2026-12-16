(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (and (bvult (_ bv11 64) (_ bv64 64)) (bvult (_ bv53 64) (_ bv64 64)))))
(check-sat)
