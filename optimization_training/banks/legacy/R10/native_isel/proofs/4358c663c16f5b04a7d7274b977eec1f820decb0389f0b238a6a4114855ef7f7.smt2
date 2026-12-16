(set-logic QF_BV)
(declare-fun x () (_ BitVec 32))
(assert (not (= (bvor (bvshl x (_ bv17 32)) (bvlshr x (_ bv15 32))) ((_ rotate_left 17) x))))
(check-sat)
