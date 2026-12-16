(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 32))
(assert (not (= (bvand (bvshl v0 (_ bv24 32)) (_ bv4278190080 32)) (bvshl v0 (_ bv24 32)))))
(check-sat)
