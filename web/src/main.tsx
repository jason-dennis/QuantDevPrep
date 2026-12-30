import '@fontsource/ibm-plex-sans/400.css';
import '@fontsource/ibm-plex-sans/500.css';
import '@fontsource/ibm-plex-sans/600.css';
import '@fontsource/ibm-plex-mono/400.css';
import '@fontsource/ibm-plex-mono/500.css';
import '@fontsource/ibm-plex-mono/600.css';
import './styles.css';
import { lazy, StrictMode, Suspense } from 'react';
import { createRoot } from 'react-dom/client';
import { Link, Redirect, Route, Switch } from 'wouter';
import { MathsPage } from './drills/MathsPage.tsx';
import { MixedPage, ProbabilityListPage, ProbabilityPage } from './drills/ProbabilityPages.tsx';
import { QuizListPage, QuizSessionPage } from './drills/QuizPages.tsx';
import { StructureListPage, StructurePage } from './drills/StructurePages.tsx';
import { RunningBar } from './interviews/Clock.tsx';
import { InterviewPage } from './interviews/InterviewPage.tsx';
import { InterviewsPage } from './interviews/InterviewsPage.tsx';
import { AddProblemPage } from './pages/AddProblemPage.tsx';
import { DashboardPage } from './pages/DashboardPage.tsx';
import { ProblemsPage } from './pages/ProblemsPage.tsx';
import { ReviewPage } from './pages/ReviewPage.tsx';
import { SubmissionsPage } from './pages/SubmissionsPage.tsx';
import { TradingPage } from './trading/TradingPage.tsx';
import { Message, Page } from './ui.tsx';

// The editor is large, and only a few pages need it.
const WorkspacePage = lazy(() => import('./workspace/WorkspacePage.tsx'));
const ChallengePage = lazy(() => import('./trading/ChallengePage.tsx'));

createRoot(document.getElementById('root')!).render(
  <StrictMode>
    <RunningBar />
    <Switch>
      <Route path="/"><Redirect to="/dashboard" replace /></Route>
      <Route path="/problems" component={ProblemsPage} />
      <Route path="/add" component={AddProblemPage} />
      <Route path="/drafts/:id">{({ id }) => <ReviewPage key={id} id={id} />}</Route>
      <Route path="/dashboard" component={DashboardPage} />
      <Route path="/submissions/:id?">{({ id }) => <SubmissionsPage id={id} />}</Route>
      <Route path="/problems/:id">{({ id }) => <Suspense><WorkspacePage key={id} id={id} /></Suspense>}</Route>
      <Route path="/trading" component={TradingPage} />
      <Route path="/trading/:id">{({ id }) => <Suspense><ChallengePage key={id} id={id} /></Suspense>}</Route>
      <Route path="/interview" component={InterviewsPage} />
      <Route path="/interview/:number">{({ number }) => <InterviewPage key={number} number={number} />}</Route>
      <Route path="/drills"><Redirect to="/drills/quiz" replace /></Route>
      <Route path="/drills/quiz" component={QuizListPage} />
      <Route path="/drills/quiz/:section">{({ section }) => <QuizSessionPage key={section} section={section} />}</Route>
      <Route path="/drills/structures" component={StructureListPage} />
      <Route path="/drills/structures/:id">{({ id }) => <StructurePage key={id} id={id} />}</Route>
      <Route path="/drills/probability" component={ProbabilityListPage} />
      <Route path="/drills/probability/mixed" component={MixedPage} />
      <Route path="/drills/probability/:id">{({ id }) => <ProbabilityPage key={id} id={id} />}</Route>
      <Route path="/drills/maths" component={MathsPage} />
      <Route>
        <Page section={null} title="Page not found">
          <Message title="There is nothing at this address"><Link className="button" href="/problems">Go to problems</Link></Message>
        </Page>
      </Route>
    </Switch>
  </StrictMode>,
);
