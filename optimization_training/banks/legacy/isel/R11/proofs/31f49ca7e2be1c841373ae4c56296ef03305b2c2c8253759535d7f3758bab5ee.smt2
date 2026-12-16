(set-logic QF_BV)
(declare-fun x () (_ BitVec 64))
(assert (not (= (bvor (bvshl x (_ bv31 64)) (bvlshr x (_ bv33 64))) ((_ rotate_left 31) x))))
(check-sat)
