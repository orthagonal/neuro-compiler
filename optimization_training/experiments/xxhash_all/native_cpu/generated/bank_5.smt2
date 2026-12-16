(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 32))
(assert (not (= (bvand (bvlshr v0 (_ bv24 32)) (_ bv255 32)) (bvlshr v0 (_ bv24 32)))))
(check-sat)
