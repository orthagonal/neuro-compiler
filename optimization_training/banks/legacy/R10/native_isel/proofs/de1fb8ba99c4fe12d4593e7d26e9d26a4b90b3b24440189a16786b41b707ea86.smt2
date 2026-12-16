(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (and (bvult (_ bv27 64) (_ bv64 64)) (bvult (_ bv37 64) (_ bv64 64)))))
(check-sat)
