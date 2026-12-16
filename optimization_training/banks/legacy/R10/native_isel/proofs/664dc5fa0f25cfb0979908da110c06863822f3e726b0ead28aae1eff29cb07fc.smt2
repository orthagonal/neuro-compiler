(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (= (bvor (bvshl x (_ bv11 64)) (bvlshr x (_ bv53 64))) ((_ rotate_left 11) x))))
(check-sat)
