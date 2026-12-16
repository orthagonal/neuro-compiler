(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (= (bvor (bvshl x (_ bv27 64)) (bvlshr x (_ bv37 64))) ((_ rotate_left 27) x))))
(check-sat)
