(set-logic QF_BV)
(declare-fun x () (_ BitVec 32))
(assert (not (= (bvor (bvshl x (_ bv11 32)) (bvlshr x (_ bv21 32))) ((_ rotate_left 11) x))))
(check-sat)
