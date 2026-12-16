(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 64))
(assert (not (= (bvand (bvand v0 (_ bv31 64)) (_ bv7 64)) (bvand v0 (_ bv7 64)))))
(check-sat)
