(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (and (bvult (_ bv31 64) (_ bv64 64)) (bvult (_ bv33 64) (_ bv64 64)))))
(check-sat)
