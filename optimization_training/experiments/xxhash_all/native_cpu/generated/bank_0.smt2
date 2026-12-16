(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 64))
(assert (not (= (bvand (bvand v0 (_ bv15 64)) (_ bv3 64)) (bvand v0 (_ bv3 64)))))
(check-sat)
