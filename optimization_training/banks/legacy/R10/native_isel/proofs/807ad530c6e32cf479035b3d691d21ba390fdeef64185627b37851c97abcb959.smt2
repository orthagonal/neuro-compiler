(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv1 32)) (_ bv1 64)))))
(check-sat)
