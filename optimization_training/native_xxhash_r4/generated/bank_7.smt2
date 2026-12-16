(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 64))
(assert (not (= (bvand (bvshl v0 (_ bv56 64)) (_ bv18374686479671623680 64)) (bvshl v0 (_ bv56 64)))))
(check-sat)
