(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv12 32)) (_ bv12 64)))))
(check-sat)
