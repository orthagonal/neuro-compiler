(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (= (bvor (bvshl x (_ bv23 64)) (bvlshr x (_ bv41 64))) ((_ rotate_left 23) x))))
(check-sat)
