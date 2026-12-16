(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (and (bvult (_ bv23 64) (_ bv64 64)) (bvult (_ bv41 64) (_ bv64 64)))))
(check-sat)
