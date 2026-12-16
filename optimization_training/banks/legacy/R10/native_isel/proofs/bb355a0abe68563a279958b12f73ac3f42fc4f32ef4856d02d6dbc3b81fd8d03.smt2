(set-logic QF_BV)
(declare-fun x () (_ BitVec 32))
(assert (not (= (bvor (bvshl x (_ bv13 32)) (bvlshr x (_ bv19 32))) ((_ rotate_left 13) x))))
(check-sat)
